/*
 * Rad Pro
 * Data log
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#include "../measurements/datalog.h"
#include "../measurements/history.h"
#include "../peripherals/flash.h"
#include "../peripherals/rtc.h"
#include "../system/cmath.h"
#include "../system/settings.h"
#include "../ui/menu.h"
#include "../ui/system.h"
#include "../ui/view.h"

#define DATALOG_PAGE_SIZE FLASH_PAGE_SIZE
#define DATALOG_PAGE_STATE_OFFSET (DATALOG_PAGE_SIZE - DATALOG_PAGE_STATE_SIZE)
#define DATALOG_PAGE_STATE_SIZE FLASH_WORD_SIZE

#define DATALOG_BUFFER_SIZE 16

#define DATALOG_ENTRY_INCREMENTAL_5BYTES 0xf0
#define DATALOG_ENTRY_ABSOLUTE 0xf1
#define DATALOG_ENTRY_SESSION_START 0xf8
#define DATALOG_ENTRY_FILLER 0xfe
#define DATALOG_ENTRY_EMPTY 0xff

typedef enum
{
    PAGESTATE_FULL = 0x00,
    PAGESTATE_RESET = 0x01,
    PAGESTATE_WRITABLE = 0xff,
} PageState;

static const Menu datalogModeMenu;

typedef struct
{
    bool active;

    uint32_t pageBase;
    uint32_t pageOffset;

    Dose dose;

    uint8_t buffer[DATALOG_BUFFER_SIZE];
    size_t bufferLength;
} DatalogWrite;

typedef struct
{
    bool active;

    uint32_t pageBase;
    uint32_t pageOffset;
    const uint8_t *page;

    uint32_t timeInterval;
    bool hasBase;
} DatalogRead;

static struct
{
    uint32_t previousTimeFast;

    DatalogWrite write;
    DatalogRead read;
} datalog;

static const uint16_t loggingModeIntervals[] = {
    0,
    60 * 60,
    10 * 60,
    1 * 60,
    10,
    1,
};

void resetDatalog(void)
{
    // Not a submenu of the data log menu, for resetMenu()
    resetMenu(&datalogModeMenu);
}

// Page management

static bool isFlashEmpty(uint32_t address, uint32_t count)
{
    const uint8_t *p = readFlash(address, count);

    for (uint32_t i = 0; i < count; i++)
    {
        if (p[i] != 0xff)
            return false;
    }

    return true;
}

static uint32_t alignAddressToFlashWordSize(uint32_t value)
{
    return (value + FLASH_WORD_SIZE - 1) & ~(FLASH_WORD_SIZE - 1);
}

static uint32_t getPreviousPage(uint32_t pageBase)
{
    if (pageBase >= (DATALOG_BASE + DATALOG_PAGE_SIZE))
        return pageBase - DATALOG_PAGE_SIZE;

    return DATALOG_END - DATALOG_PAGE_SIZE;
}

NOINLINE static uint32_t getNextPage(uint32_t pageBase)
{
    if (pageBase < (DATALOG_END - DATALOG_PAGE_SIZE))
        return pageBase + DATALOG_PAGE_SIZE;

    return DATALOG_BASE;
}

static PageState readPageState(uint32_t pageBase)
{
    const uint8_t *pageStateData = readFlash(pageBase + DATALOG_PAGE_STATE_OFFSET, DATALOG_PAGE_STATE_SIZE);

    // Check page state trailing bytes
    for (uint8_t i = 1; i < DATALOG_PAGE_STATE_SIZE; i++)
        if (pageStateData[i] != 0xff)
            return PAGESTATE_RESET;

    // Check page state first byte
    PageState pageState = pageStateData[0];

    switch (pageState)
    {
    case PAGESTATE_FULL:
    case PAGESTATE_WRITABLE:
        return pageState;

    default:
        return PAGESTATE_RESET;
    }
}

// Value encoder/decoder (big endian)

NOINLINE static uint32_t encodeUInt32(uint8_t *p, uint32_t value, uint32_t count)
{
    for (uint32_t i = count; i-- > 0;)
    {
        p[i] = value;
        value >>= 8;
    }

    return count;
}

NOINLINE static uint32_t decodeUInt32(const uint8_t *p, uint32_t count)
{
    uint32_t value = 0;

    while (count--)
        value = (value << 8) | *p++;

    return value;
}

// Variable value encoder/decoder: the number of leading ones of the first byte
// is the number of bytes that follow. Values of 1 to 4 bytes have 7 bits per
// byte; values of 5 bytes have 32 bits, after a byte with no value bits.

static uint32_t encodeVariableUInt32(uint8_t *p, uint32_t value)
{
    uint32_t count = 1;
    while ((count < 5) && (value >> (7 * count)))
        count++;

    encodeUInt32(p, value, count);
    p[0] |= 0xff00 >> (count - 1);

    return count;
}

static uint32_t decodeVariableUInt32(const uint8_t *p, uint32_t *value)
{
    // Not a value
    if (p[0] > DATALOG_ENTRY_INCREMENTAL_5BYTES)
        return 0;

    uint32_t count = 1;
    while (p[0] & (0x100 >> count))
        count++;

    // Remove the leading ones (5 bytes: they are shifted out)
    *value = decodeUInt32(p, count);
    if (count < 5)
        *value &= (1 << (7 * count)) - 1;

    return count;
}

// Datalog write

static void writePageStateAndAdvance(PageState pageState)
{
    datalog.write.pageOffset = 0;

    // Write page state
    uint8_t pageStateData[DATALOG_PAGE_STATE_SIZE];
    pageStateData[0] = pageState;
    memset(pageStateData + 1, 0xff, DATALOG_PAGE_STATE_SIZE - 1);

    if (!writeFlash(datalog.write.pageBase + DATALOG_PAGE_STATE_OFFSET, pageStateData, DATALOG_PAGE_STATE_SIZE))
    {
        // Erase and try again
        eraseFlash(datalog.write.pageBase);
        writeFlash(datalog.write.pageBase + DATALOG_PAGE_STATE_OFFSET, pageStateData, DATALOG_PAGE_STATE_SIZE);
    }

    // Advance to next page
    datalog.write.pageBase = getNextPage(datalog.write.pageBase);

    // Erase
    if (!isFlashEmpty(datalog.write.pageBase, DATALOG_PAGE_SIZE))
        eraseFlash(datalog.write.pageBase);
}

static void flushDatalogBuffer(void)
{
    uint32_t alignedLength = alignAddressToFlashWordSize(datalog.write.bufferLength);
    memset(datalog.write.buffer + datalog.write.bufferLength, DATALOG_ENTRY_FILLER, alignedLength - datalog.write.bufferLength);

    writeFlash(datalog.write.pageBase + datalog.write.pageOffset, datalog.write.buffer, alignedLength);

    datalog.write.pageOffset += alignedLength;
    datalog.write.bufferLength = 0;
}

static bool appendDatalogEntryToCurrentPage(const uint8_t *entry, uint32_t count)
{
    // Fail if entry does not fit within page
    if ((datalog.write.pageOffset + datalog.write.bufferLength + count) > DATALOG_PAGE_STATE_OFFSET)
        return false;

    // Append
    memcpy(datalog.write.buffer + datalog.write.bufferLength, entry, count);
    datalog.write.bufferLength += count;

    // Flush if buffer full
    if (datalog.write.bufferLength >= FLASH_WORD_SIZE)
        flushDatalogBuffer();

    return true;
}

static bool appendDatalogEntryWithPageRollover(const uint8_t *entry, uint32_t count)
{
    if (appendDatalogEntryToCurrentPage(entry, count))
        return true;

    // Flush pending entries to the current page, so the next page starts
    // with a self-contained absolute entry
    flushDatalogBuffer();
    writePageStateAndAdvance(PAGESTATE_FULL);

    return appendDatalogEntryToCurrentPage(entry, count);
}

static void writeDatalogSessionStart(void)
{
    const uint8_t sessionStartEntry[] = {DATALOG_ENTRY_SESSION_START};

    appendDatalogEntryWithPageRollover(sessionStartEntry, sizeof(sessionStartEntry));
}

static void appendDatalogAbsoluteEntry(void)
{
    datalog.write.dose.time = getDeviceTime();
    datalog.write.dose.pulseCount = getTubePulseCount();

    uint8_t entry[9];
    uint8_t *p = entry;

    *p++ = DATALOG_ENTRY_ABSOLUTE + (settings.loggingMode - 1);
    p += encodeUInt32(p, datalog.write.dose.time, 4);
    p += encodeUInt32(p, datalog.write.dose.pulseCount, 4);

    appendDatalogEntryWithPageRollover(entry, sizeof(entry));

    stopDatalogRead();
}

static bool appendDatalogIncrementalEntry(void)
{
    uint32_t pulseCount = getTubePulseCount();
    uint32_t value = pulseCount - datalog.write.dose.pulseCount;

    uint8_t entry[5];
    uint32_t count = encodeVariableUInt32(entry, value);

    if (!appendDatalogEntryToCurrentPage(entry, count))
        return false;

    datalog.write.dose.pulseCount = pulseCount;
    datalog.write.dose.time += loggingModeIntervals[settings.loggingMode];

    return true;
}

void startDatalog(void)
{
    if (settings.loggingMode == DATALOG_LOGGINGMODE_OFF)
        return;

    datalog.write.active = true;

    writeDatalogSessionStart();
    appendDatalogAbsoluteEntry();
}

void stopDatalog(void)
{
    if (!datalog.write.active)
        return;

    appendDatalogAbsoluteEntry();

    datalog.write.active = false;
}

void writeDatalogTimeChange(void)
{
    if (datalog.write.active)
        appendDatalogAbsoluteEntry();
}

void clearDatalog(void)
{
    flushDatalogBuffer();
    writePageStateAndAdvance(PAGESTATE_RESET);
    clearHistory();

    stopDatalogRead();

    // Re-establish a session baseline so logging continues on the fresh page
    // instead of starting with a bare incremental entry
    if (datalog.write.active)
    {
        writeDatalogSessionStart();
        appendDatalogAbsoluteEntry();
    }
}

void updateDatalog(void)
{
    uint32_t timeFast = getDeviceTimeFast();
    if (timeFast != datalog.previousTimeFast)
    {
        datalog.previousTimeFast = timeFast;

        if (datalog.write.active && !datalog.read.active)
        {
            uint32_t time = getDeviceTime();
            uint32_t elapsedTime = time - datalog.write.dose.time;
            uint32_t loggingInterval = loggingModeIntervals[settings.loggingMode];

            if (elapsedTime == loggingInterval)
            {
                if (!appendDatalogIncrementalEntry())
                    appendDatalogAbsoluteEntry();
            }
            else if (elapsedTime > loggingInterval)
                appendDatalogAbsoluteEntry();
        }
    }
}

// Datalog read

static void readPage(void)
{
    datalog.read.page = readFlash(datalog.read.pageBase, DATALOG_PAGE_SIZE);
    datalog.read.pageOffset = 0;
}

static bool setDatalogTail(void)
{
    // Gets most recent datalog page
    for (uint32_t pageBase = DATALOG_BASE; pageBase < DATALOG_END; pageBase += DATALOG_PAGE_SIZE)
    {
        if (readPageState(pageBase) == PAGESTATE_WRITABLE)
        {
            datalog.read.pageBase = pageBase;

            return true;
        }
    }

    return false;
}

static bool setDatalogHead(void)
{
    // Get most recent datalog page
    if (!setDatalogTail())
        return false;

    // Move back to oldest datalog page
    while (true)
    {
        uint32_t previousPageBase = getPreviousPage(datalog.read.pageBase);

        if (readPageState(previousPageBase) != PAGESTATE_FULL)
            return true;

        datalog.read.pageBase = previousPageBase;
    }
}

// Takes over a read in progress: loading the history at power-on (with USB
// connected) aborts a data log download, which startDatalog() would abort
// right after anyway. The download then ends with an error record.
bool startDatalogRead(void)
{
    datalog.read.active = false;

    if (!setDatalogHead())
        return false;

    readPage();

    datalog.read.active = true;
    datalog.read.hasBase = false;

    return true;
}

void stopDatalogRead(void)
{
    static const uint8_t datalogEndOfRead = DATALOG_ENTRY_EMPTY;

    datalog.read.active = false;
    datalog.read.page = &datalogEndOfRead;
    datalog.read.pageOffset = 0;
}

bool isDatalogReadActive(void)
{
    return datalog.read.active;
}

bool readDatalog(DatalogRecord *record)
{
    record->sessionStart = false;

    while (true)
    {
        // Out of data?
        if (datalog.read.pageOffset >= DATALOG_PAGE_STATE_OFFSET)
        {
            if (datalog.read.page[DATALOG_PAGE_STATE_OFFSET] == PAGESTATE_WRITABLE)
                break;

            datalog.read.pageBase = getNextPage(datalog.read.pageBase);

            readPage();
        }

        uint32_t value;
        uint32_t count = decodeVariableUInt32(datalog.read.page + datalog.read.pageOffset, &value);
        if (count)
        {
            datalog.read.pageOffset += count;

            // Skip incremental entries without a preceding absolute entry
            // (e.g. at the start of the oldest page after the log wrapped)
            if (!datalog.read.hasBase)
                continue;

            record->dose.pulseCount += value;
            record->dose.time += datalog.read.timeInterval;

            return true;
        }
        else
        {
            uint8_t c = datalog.read.page[datalog.read.pageOffset];

            if (c < (DATALOG_ENTRY_ABSOLUTE + (DATALOG_LOGGINGMODE_NUM - 1)))
            {
                // Time interval, absolute timestamp and pulse count value
                uint32_t mode = (c - DATALOG_ENTRY_ABSOLUTE) + 1;
                datalog.read.timeInterval = loggingModeIntervals[mode];
                record->dose.time = decodeUInt32(datalog.read.page + datalog.read.pageOffset + 1, 4);
                record->dose.pulseCount = decodeUInt32(datalog.read.page + datalog.read.pageOffset + 5, 4);
                datalog.read.pageOffset += 9;
                datalog.read.hasBase = true;

                return true;
            }
            else if (c == DATALOG_ENTRY_SESSION_START)
            {
                // Session start
                datalog.read.pageOffset++;
                record->sessionStart = true;
            }
            else if (c < DATALOG_ENTRY_EMPTY)
            {
                // Fill bytes
                datalog.read.pageOffset++;
            }
            else // if (c == DATALOG_ENTRY_EMPTY)
            {
                if (datalog.read.active &&
                    (datalog.read.page[DATALOG_PAGE_STATE_OFFSET] != PAGESTATE_WRITABLE))
                    datalog.read.pageOffset++;
                else
                    break;
            }
        }
    }

    // End of data
    datalog.read.active = false;

    return false;
}

// Initialization

void initDatalog(void)
{
    // Get most recent datalog page
    if (!setDatalogTail())
    {
        eraseFlash(DATALOG_BASE);

        datalog.read.pageBase = DATALOG_BASE;
    }

    // Get most recent record
    readPage();
    uint32_t startPageBase = datalog.read.pageBase;

    DatalogRecord record;
    while (readDatalog(&record))
    {
        // Recover from page rollover
        if (datalog.read.pageBase != startPageBase)
        {
            datalog.read.pageOffset = 0;

            break;
        }
    }

    // Validate rest of page empty
    if (!isFlashEmpty(datalog.read.pageBase + datalog.read.pageOffset, DATALOG_PAGE_SIZE - datalog.read.pageOffset))
    {
        eraseFlash(datalog.read.pageBase);

        datalog.read.pageOffset = 0;
    }

    // Set write head
    datalog.write.pageBase = datalog.read.pageBase;
    datalog.write.pageOffset = alignAddressToFlashWordSize(datalog.read.pageOffset);
}

// Logging mode menu

static cstring loggingModeMenuOptions[] = {
    STRING_OFF,
    STRING_EVERY_HOUR,
    STRING_EVERY10_MINUTES,
    STRING_EVERY_MINUTE,
    STRING_EVERY10_SECONDS,
    STRING_EVERY_SECOND,
};

static void onDatalogModeMenuSelect(menu_size_t index)
{
    if (settings.loggingMode == index)
        return;

    if (index == DATALOG_LOGGINGMODE_OFF)
    {
        // Stop before updating the mode, so the closing entry records the active mode
        stopDatalog();

        settings.loggingMode = index;
    }
    else
    {
        bool loggingWasOff = (settings.loggingMode == DATALOG_LOGGINGMODE_OFF);

        // Update the mode before starting, so startDatalog() does not early-out
        settings.loggingMode = index;

        if (loggingWasOff)
            startDatalog();
        else
            // Interval changed mid-session: write a fresh absolute entry so the
            // new interval is recorded and read-back timestamps stay correct
            writeDatalogTimeChange();
    }
}

static MenuState datalogModeMenuState;

static const Menu datalogModeMenu = {
    .title = STRING_LOGGING_MODE,
    .state = &datalogModeMenuState,
    MENU_STRINGS(loggingModeMenuOptions),
    MENU_SETTING(loggingMode),
    .settingReadOnly = true,
    .onSelect = onDatalogModeMenuSelect,
    .parent = &datalogMenu,
};

// Data log clear notifications

static const Notification datalogClearSuccessNotification = {
    .title = STRING_RESET,
    .message = STRING_NOTIFICATION_DATALOG_RESET_SUCCESS,
};

static void onDatalogClear(void)
{
    clearDatalog();

    showNotification(&datalogClearSuccessNotification);
}

static const Notification datalogClearNotification = {
    .title = STRING_RESET,
    .message = STRING_NOTIFICATION_DATALOG_RESET_CONFIRM,
    .onSelect = onDatalogClear,
};

// Data log menu

static const char *onDatalogMenuGetOption(menu_size_t index, MenuStyle *menuStyle)
{
    if (index == 0)
        return getString(STRING_LOGGING_MODE);

    // Not a submenu
    *menuStyle = 0;

    return getString(STRING_RESET);
}

static void onDatalogMenuSelect(menu_size_t index)
{
    if (index == 0)
        showMenu(&datalogModeMenu);
    else
        showNotification(&datalogClearNotification);
}

static MenuState datalogMenuState;

const Menu datalogMenu = {
    .title = STRING_DATALOG,
    .state = &datalogMenuState,
    MENU_CUSTOM(onDatalogMenuGetOption, 2),
    .onSelect = onDatalogMenuSelect,
    .parent = &settingsMenu,
};
