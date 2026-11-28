#include <assert.h>

#include "../platform.io/src/system/settings.c"

static union
{
    State alignment;
    uint8_t bytes[STATES_SIZE];
} page;
static bool tearCommit;
static Dose tubeDose;
static Dose cumulativeDose;

const uint8_t *readFlash(uint32_t address, uint32_t count)
{
    assert(address >= STATES_BASE && address < STATES_END && count <= STATES_END - address);
    return page.bytes + (address - STATES_BASE);
}

bool writeFlash(uint32_t address, const uint8_t *data, uint32_t count)
{
    uint8_t *destination = (uint8_t *)readFlash(address, count);
    assert(count && count % FLASH_WORD_SIZE == 0);
    if (count == FLASH_WORD_SIZE && tearCommit)
    {
        // A real cut can leave some commit bits erased and some programmed.
        assert(destination[0] == UINT8_MAX && data[0] == 0);
        destination[0] = data[0];
        return false;
    }
    for (uint32_t i = 0; i < count; ++i)
    {
        assert(destination[i] == UINT8_MAX);
        destination[i] = data[i];
    }
    return true;
}

bool eraseFlash(uint32_t address)
{
    assert(address == STATES_BASE);
    memset(page.bytes, UINT8_MAX, sizeof(page.bytes));
    return true;
}

uint32_t getTubeTime(void) { return tubeDose.time; }
uint32_t getTubePulseCount(void) { return tubeDose.pulseCount; }
void setTubeTime(uint32_t value) { tubeDose.time = value; }
void setTubePulseCount(uint32_t value) { tubeDose.pulseCount = value; }
uint32_t getCumulativeDoseTime(void) { return cumulativeDose.time; }
uint32_t getCumulativeDosePulseCount(void) { return cumulativeDose.pulseCount; }
void setCumulativeDoseTime(uint32_t value) { cumulativeDose.time = value; }
void setCumulativeDosePulseCount(uint32_t value) { cumulativeDose.pulseCount = value; }

int main(void)
{
    eraseFlash(STATES_BASE);
    initSettings();
    settings.doseUnits = DOSE_UNITS_CPM;
    tubeDose.pulseCount = 111;
    saveSettings();

    settings.doseUnits = DOSE_UNITS_CPS;
    tubeDose.pulseCount = 222;
    tearCommit = true;
    saveSettings();
    initSettings();
    assert(settings.doseUnits == DOSE_UNITS_CPM && tubeDose.pulseCount == 111);
    assert(stateOffset == 2 * sizeof(State));

    tearCommit = false;
    settings.doseUnits = DOSE_UNITS_CPS;
    tubeDose.pulseCount = 333;
    saveSettings();
    initSettings();
    assert(settings.doseUnits == DOSE_UNITS_CPS && tubeDose.pulseCount == 333);
    return 0;
}
