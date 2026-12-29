/*
 * Rad Pro
 * UI strings: Polish
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

// Application name
#define STRING_APP_NAME "Rad Pro"

// Styling characters
#define STRING_EMPTY ""
#define STRING_NUMBERS "0123456789.:‒"
#define STRING_ELLIPSIS "..."
#define STRING_PLUSMINUS "±"
#define STRING_PERCENT "%"
#define STRING_NOVALUE "‒"
#define STRING_LESSTHAN "< "

// Units
#define STRING_NANO "n"
#define STRING_MICRO "µ"
#define STRING_MILLI "m"
#define STRING_KILO "k"
#define STRING_MEGA "M"
#define STRING_GIGA "G"
#define STRING_SIEVERT "Sievert"
#define STRING_SV "Sv"
#define STRING_SVH "Sv/h"
#define STRING_REM "rem"
#define STRING_REMH "rem/h"
#define STRING_ROENTGEN "Roentgen"
#define STRING_R "R"
#define STRING_RH "R/h"
#define STRING_CPM "cpm"
#define STRING_CPS "cps"
#define STRING_BG "BG"
#define STRING_BGD "BGd"
#define STRING_CPMUSVH "cpm/µSv/h"
#define STRING_MICROSECONDS "µs"
#define STRING_SECONDS "s"
#define STRING_KHZ "kHz"
#define STRING_VOLT_UNIT "V"
#define STRING_VOLT_PER_METER_UNIT "V/m"
#define STRING_TESLA "Tesla"
#define STRING_TESLA_UNIT "T"
#define STRING_GAUSS "Gauss"
#define STRING_GAUSS_UNIT "G"

// Units for indicating Geiger tube pulse count, as in "1 count" or "14 counts"
#define STRING_COUNT "imp"
#define STRING_COUNTS "imp"

// Time strings
#define STRING_24_HOURS "24 godziny"
#define STRING_12_HOURS "12 godzin"
#define STRING_6_HOURS "6 godzin"
#define STRING_3_HOURS "3 godziny"
#define STRING_1_HOUR "1 godzina"
#define STRING_30_MINUTES "30 minut"
#define STRING_10_MINUTES "10 minut"
#define STRING_5_MINUTES "5 minut"
#define STRING_2_MINUTES "2 minuty"
#define STRING_1_MINUTE "1 minuta"
#define STRING_30_SECONDS "30 sekund"
#define STRING_10_SECONDS "10 sekund"
#define STRING_5_SECONDS "5 sekund"
#define STRING_1_SECOND "1 sekunda"

// Strength strings
#define STRING_OFF "Wył."
#define STRING_VERY_LOW "Bardzo niska"
#define STRING_LOW "Niska"
#define STRING_MEDIUM "Średnia"
#define STRING_HIGH "Wysoka"

// Firmware checksum failure notification
#define STRING_SPLASH_FIRMWARE_CHECKSUM_FAILURE "OSTRZEŻENIE\n\nNiepowodzenie sumy kontrolnej oprogramowania."

// Shown while the firmware is being updated
#define STRING_SPLASH_UPDATE_MODE "Tryb aktualizacji"

// Custom HV profile notification
#define STRING_NOTIFICATION_HVCUSTOM "OSTRZEŻENIE\n\nNieprawidłowe wartości mogą uszkodzić urządzenie."

// Data log reset notification
#define STRING_NOTIFICATION_DATALOG_RESET_CONFIRM "Zresetować dziennik danych?\n\nWszystkie rekordy zostaną usunięte."

// Data log reset success notification
#define STRING_NOTIFICATION_DATALOG_RESET_SUCCESS "SUKCES\n\nDziennik danych został zresetowany."

// Dose reset notification
#define STRING_NOTIFICATION_DOSE_RESET_CONFIRM "Zresetować dawkę?"

// Measurements title strings
#define STRING_INSTANTANEOUS "Chwilowe"
#define STRING_AVERAGE "Średnie"
#define STRING_CUMULATIVE "Skumulowane"
#define STRING_HISTORY "Historia"
#define STRING_ELECTRIC_FIELD "P. elektryczne"
#define STRING_MAGNETIC_FIELD "P. magnetyczne"

// Measurements secondary view strings
#define STRING_TIME "Czas"
#define STRING_MAX "Maks"
#define STRING_RATE "Natężenie"
#define STRING_DOSE "Dawka"

// Measurements info strings
#define STRING_ALERT_FAULT "USTERKA"
#define STRING_ALERT_DONE "ZAKOŃCZONO"

// History period strings
#define STRING_HISTORY_10_MINUTES "10 min"
#define STRING_HISTORY_1_HOUR "1 h"
#define STRING_HISTORY_1_DAY "1 d"
#define STRING_HISTORY_1_WEEK "1 tydz"
#define STRING_HISTORY_1_MONTH "1 mies"
#define STRING_HISTORY_1_YEAR "1 r"

// Apps menu items
#define STRING_EMF_METER "Miernik EMF"
#define STRING_CLOUD_CHAMBER "Komora mgłowa"
#define STRING_INTERVALS "Interwały"

// Settings menu items
#define STRING_SETTINGS "Ustawienia"
#define STRING_PULSES "Impulsy"
#define STRING_ALERTS "Alerty"
#define STRING_MEASUREMENTS "Pomiary"
#define STRING_GEIGER_TUBE "Lampa Geigera"
#define STRING_DATALOG "Dziennik danych"
#define STRING_DISPLAY "Wyświetlacz"
#define STRING_DATE_AND_TIME "Data i czas"
#define STRING_POWER "Zasilanie"
#define STRING_RANDOM_GENERATOR "Generator losowy"
#define STRING_GAME "Szachy"
#define STRING_STATISTICS "Statystyki"

// Pulses menu items
#define STRING_SOUND "Dźwięk"
#define STRING_VOICE "Głos"
#define STRING_VIBRATION "Wibracja"
#define STRING_PULSE_LED "LED impulsu"
#define STRING_DISPLAY_FLASH "Błysk wyświetlacza"
#define STRING_THRESHOLD "Próg"

// Alerts menu items
#define STRING_INDICATION "Wskazanie"
#define STRING_RATE_WARNING "Ostrzeżenie natężenia"
#define STRING_RATE_ALARM "Alarm natężenia"
#define STRING_DOSE_WARNING "Ostrzeżenie dawki"
#define STRING_DOSE_ALARM "Alarm dawki"
#define STRING_ELECTRIC_FIELD_ALARM "Alarm p. elektrycznego"
#define STRING_MAGNETIC_FIELD_ALARM "Alarm p. magnetycznego"

// Measurements menu items
#define STRING_SOURCE_COMPENSATION "Komp. źródła"
#define STRING_DOSE_UNITS "Jednostki dawki"
#define STRING_SECONDARY_DOSE_UNITS "Drugorzędne jednostki dawki"
#define STRING_MAGNETIC_FIELD_UNITS "Jednostki p. magnetycznego"

// Source menu compensation items
#define STRING_CS137 "Brak (Cs-137)"
#define STRING_CO60 "Co-60"
#define STRING_TC99M "Tc-99m"
#define STRING_I131 "I-131"
#define STRING_LU177 "Lu-177"
#define STRING_AM241 "Am-241"
#define STRING_RADIUM "Rad"
#define STRING_URANIUM_ORE "Ruda uranu"
#define STRING_URANIUM_GLASS "Szkło uranowe"
#define STRING_DEPLETED_URANIUM "Uran zubożony"
#define STRING_THORIUM_ORE "Ruda toru"
#define STRING_XRAYS "X-ray (60 kV)"
#define STRING_K40 "K-40"
#define STRING_BACKGROUND_RADIATION "Promieniotwórczość naturalna"

// Instantaneous menu items
#define STRING_ADAPTIVE_FAST "Adaptacyjne szybkie"
#define STRING_ADAPTIVE_PRECISION "Adaptacyjne precyzyjne"

// Average menu items
#define STRING_UNLIMITED "Nieograniczone"
#define STRING_50_CONFIDENCE "±50% pewności"
#define STRING_20_CONFIDENCE "±20% pewności"
#define STRING_10_CONFIDENCE "±10% pewności"
#define STRING_5_CONFIDENCE "±5% pewności"
#define STRING_2_CONFIDENCE "±2% pewności"
#define STRING_1_CONFIDENCE "±1% pewności"

// Geiger tube menu items
#define STRING_TUBE_TYPE "Typ rury"
#define STRING_SENSITIVITY "Czułość"
#define STRING_DEAD_TIME_COMPENSATION "Komp. czasu martwego"
#define STRING_HVPROFILE "Profil HV"

// Geiger tube type strings
#define STRING_J305 "J305"
#define STRING_M4011 "M4011"
#define STRING_J321 "J321"
#define STRING_HH614 "HH614"
#define STRING_SBM20 "SBM20"
#define STRING_SI3BG "SI3BG"
#define STRING_LND7317 "LND 7317"

// Geiger tube sensitivity strings
#define STRING_TUBE_DEFAULT "Domyślna rura"

// HV profile menu items
#define STRING_FACTORY_DEFAULT "Domyślne fabryczne"
#define STRING_ACCURACY "Dokładność"
#define STRING_ENERGY_SAVING "Oszczędzanie energii"
#define STRING_CUSTOM "Niestandardowy"

// Custom HV profile menu items
#define STRING_PWMFREQUENCY "Częstotliwość PWM"
#define STRING_PWMDUTY_CYCLE "Cykl pracy PWM"

// Data log menu items
#define STRING_LOGGING_MODE "Tryb logowania"
#define STRING_RESET "Resetuj"

// Data log options menu items
#define STRING_EVERY_HOUR "Co godzinę"
#define STRING_EVERY10_MINUTES "Co 10 minut"
#define STRING_EVERY_MINUTE "Co minutę"
#define STRING_EVERY10_SECONDS "Co 10 sekund"
#define STRING_EVERY_SECOND "Co sekundę"

// Display menu items
#define STRING_THEME "Motyw"
#define STRING_BRIGHTNESS "Jasność"
#define STRING_CONTRAST "Kontrast"
#define STRING_SLEEP "Uśpienie"

// Display theme menu items
#define STRING_THEME_DAY "Dzień"
#define STRING_THEME_DUSK "Zmierzch"
#define STRING_THEME_NIGHT "Noc"

// Display contrast menu items prefix (followed by a number from 1 to 8)
#define STRING_CONTRAST_LEVEL "Poziom"

// Display sleep menu items
#define STRING_ALWAYS_OFF "Zawsze wyłączony"
#define STRING_ALWAYS_ON "Zawsze włączony"

// Sound menu items
#define STRING_PULSESTYLE "Styl impulsu"
#define STRING_PULSEVOLUME "Głośność impulsu"
#define STRING_ALERTSTYLE "Styl alertu"
#define STRING_ALERTVOLUME "Głośność alertu"
#define STRING_VOICEVOLUME "Głośność głosu"

// Sound alert style menu items
#define STRING_SHORT "Krótki"
#define STRING_LONG "Długi"

// Sound pulses menu items
#define STRING_CLICKS "Kliknięcia"
#define STRING_CHIRPS "Ćwierkanie"
#define STRING_BEEPS "Piski"

// Time and date menu items
#define STRING_TIME_ZONE "Strefa czasowa"
#define STRING_YEAR "Rok"
#define STRING_MONTH "Miesiąc"
#define STRING_DAY "Dzień"
#define STRING_HOUR "Godzina"
#define STRING_MINUTE "Minuta"
#define STRING_TIME_FORMAT "Format czasu"

// Time zone menu items
#define STRING_UTCMINUS "UTC-"
#define STRING_UTCPLUS "UTC+"

// Hour menu items
#define STRING_AM "AM"
#define STRING_PM "PM"

// Time format menu items
#define STRING_24_HOUR "24-godzinny"
#define STRING_12_HOUR "12-godzinny"

// Power menu items
#define STRING_BATTERY "Bateria"
#define STRING_USB_AUTOPOWER_ON "USB automatyczne włączanie"

// Battery type menu items
#define STRING_NI_MH "Ni-MH"
#define STRING_ALKALINE "Alkaliczne"

// Random generator menu items
#define STRING_ASCII "ASCII"
#define STRING_ALPHANUMERIC "Alfanumeryczny"
#define STRING_HEXADECIMAL "Szesnastkowy"
#define STRING_DECIMAL "Dziesiętny"
#define STRING_BINARY "Binarny"
#define STRING_100_SIDED_DIE "Kostka 100-ścienna (0-99)"
#define STRING_20_SIDED_DIE "Kostka 20-ścienna"
#define STRING_12_SIDED_DIE "Kostka 12-ścienna"
#define STRING_10_SIDED_DIE "Kostka 10-ścienna (0-9)"
#define STRING_8_SIDED_DIE "Kostka 8-ścienna"
#define STRING_6_SIDED_DIE "Kostka 6-ścienna"
#define STRING_4_SIDED_DIE "Kostka 4-ścienna"
#define STRING_COIN_FLIP "Rzut monetą (0-1)"

// Game menu items
#define STRING_PLAY_WHITE "Graj białymi"
#define STRING_PLAY_BLACK "Graj czarnymi"
#define STRING_CONTINUE_GAME "Kontynuuj grę"
#define STRING_NEW_GAME "Nowa gra"
#define STRING_STRENGTH "Siła"

// Game strength menu items prefix (followed by a number from 1 to 8)
#define STRING_GAME_LEVEL "Poziom"

// Statistics view items
#define STRING_TUBE_LIFE "Żywotność lampy"
#define STRING_TUBE "Lampa"
#define STRING_LIFE "Żywotność"
#define STRING_DEAD_TIME "Czas martwy"
#define STRING_DEVICE_ID "ID urządzenia"
#define STRING_DEVICE "Urządzenie"
#define STRING_ID "ID"
