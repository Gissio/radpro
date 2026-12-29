/*
 * Rad Pro
 * UI strings: Dutch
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
#define STRING_ROENTGEN "Röntgen"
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
#define STRING_COUNT "tell"
#define STRING_COUNTS "tell"

// Time strings
#define STRING_24_HOURS "24 uur"
#define STRING_12_HOURS "12 uur"
#define STRING_6_HOURS "6 uur"
#define STRING_3_HOURS "3 uur"
#define STRING_1_HOUR "1 uur"
#define STRING_30_MINUTES "30 minuten"
#define STRING_10_MINUTES "10 minuten"
#define STRING_5_MINUTES "5 minuten"
#define STRING_2_MINUTES "2 minuten"
#define STRING_1_MINUTE "1 minuut"
#define STRING_30_SECONDS "30 seconden"
#define STRING_10_SECONDS "10 seconden"
#define STRING_5_SECONDS "5 seconden"
#define STRING_1_SECOND "1 seconde"

// Strength strings
#define STRING_OFF "Uit"
#define STRING_VERY_LOW "Zeer laag"
#define STRING_LOW "Laag"
#define STRING_MEDIUM "Gemiddeld"
#define STRING_HIGH "Hoog"

// Firmware checksum failure notification
#define STRING_SPLASH_FIRMWARE_CHECKSUM_FAILURE "WAARSCHUWING\n\nFirmware checksum mislukt."

// Shown while the firmware is being updated
#define STRING_SPLASH_UPDATE_MODE "Updatemodus"

// Custom HV profile notification
#define STRING_NOTIFICATION_HVCUSTOM "WAARSCHUWING\n\nVerkeerde waarden kunnen het apparaat beschadigen."

// Data log reset notification
#define STRING_NOTIFICATION_DATALOG_RESET_CONFIRM "Gegevenslog resetten?\n\nAlle records worden verwijderd."

// Data log reset success notification
#define STRING_NOTIFICATION_DATALOG_RESET_SUCCESS "SUCCES\n\nGegevenslog is gereset."

// Dose reset notification
#define STRING_NOTIFICATION_DOSE_RESET_CONFIRM "Dosis resetten?"

// Measurements title strings
#define STRING_INSTANTANEOUS "Momentaan"
#define STRING_AVERAGE "Gemiddeld"
#define STRING_CUMULATIVE "Cumulatief"
#define STRING_HISTORY "Geschiedenis"
#define STRING_ELECTRIC_FIELD "Elektrisch veld"
#define STRING_MAGNETIC_FIELD "Magnetisch veld"

// Measurements secondary view strings
#define STRING_TIME "Tijd"
#define STRING_MAX "Max"
#define STRING_RATE "Snelheid"
#define STRING_DOSE "Dosis"

// Measurements info strings
#define STRING_ALERT_FAULT "FOUT"
#define STRING_ALERT_DONE "KLAAR"

// History period strings
#define STRING_HISTORY_10_MINUTES "10 min"
#define STRING_HISTORY_1_HOUR "1 u"
#define STRING_HISTORY_1_DAY "1 d"
#define STRING_HISTORY_1_WEEK "1 w"
#define STRING_HISTORY_1_MONTH "1 m"
#define STRING_HISTORY_1_YEAR "1 j"

// Apps menu items
#define STRING_EMF_METER "EMF-meter"
#define STRING_CLOUD_CHAMBER "Nevelkamer"
#define STRING_INTERVALS "Intervallen"

// Settings menu items
#define STRING_SETTINGS "Instellingen"
#define STRING_PULSES "Pulsen"
#define STRING_ALERTS "Waarschuwingen"
#define STRING_MEASUREMENTS "Metingen"
#define STRING_GEIGER_TUBE "Geigerteller"
#define STRING_DATALOG "Gegevenslog"
#define STRING_DISPLAY "Scherm"
#define STRING_DATE_AND_TIME "Datum en tijd"
#define STRING_POWER "Energie"
#define STRING_RANDOM_GENERATOR "Willekeurige generator"
#define STRING_GAME "Schaken"
#define STRING_STATISTICS "Statistieken"

// Pulses menu items
#define STRING_SOUND "Geluid"
#define STRING_VOICE "Stem"
#define STRING_VIBRATION "Trilling"
#define STRING_PULSE_LED "Puls-LED"
#define STRING_DISPLAY_FLASH "Schermflits"
#define STRING_THRESHOLD "Drempel"

// Alerts menu items
#define STRING_INDICATION "Indicatie"
#define STRING_RATE_WARNING "Snelheidswaarschuwing"
#define STRING_RATE_ALARM "Snelheidsalarm"
#define STRING_DOSE_WARNING "Dosiswaarschuwing"
#define STRING_DOSE_ALARM "Dosisalarm"
#define STRING_ELECTRIC_FIELD_ALARM "Alarm elektrisch veld"
#define STRING_MAGNETIC_FIELD_ALARM "Alarm magnetisch veld"

// Measurements menu items
#define STRING_SOURCE_COMPENSATION "Broncompensatie"
#define STRING_DOSE_UNITS "Dosiseenheden"
#define STRING_SECONDARY_DOSE_UNITS "Secundaire dosiseenheden"
#define STRING_MAGNETIC_FIELD_UNITS "Magnetisch veld eenheden"

// Source menu compensation items
#define STRING_CS137 "Geen (Cs-137)"
#define STRING_CO60 "Co-60"
#define STRING_TC99M "Tc-99m"
#define STRING_I131 "I-131"
#define STRING_LU177 "Lu-177"
#define STRING_AM241 "Am-241"
#define STRING_RADIUM "Radium"
#define STRING_URANIUM_ORE "Uraniumerts"
#define STRING_URANIUM_GLASS "Uraniumglas"
#define STRING_DEPLETED_URANIUM "Verarmd uranium"
#define STRING_THORIUM_ORE "Thoriumerts"
#define STRING_XRAYS "Röntgen (60 kV)"
#define STRING_K40 "K-40"
#define STRING_BACKGROUND_RADIATION "Achtergrondstraling"

// Instantaneous menu items
#define STRING_ADAPTIVE_FAST "Adaptief snel"
#define STRING_ADAPTIVE_PRECISION "Adaptief precisie"

// Average menu items
#define STRING_UNLIMITED "Onbeperkt"
#define STRING_50_CONFIDENCE "±50% vertrouwen"
#define STRING_20_CONFIDENCE "±20% vertrouwen"
#define STRING_10_CONFIDENCE "±10% vertrouwen"
#define STRING_5_CONFIDENCE "±5% vertrouwen"
#define STRING_2_CONFIDENCE "±2% vertrouwen"
#define STRING_1_CONFIDENCE "±1% vertrouwen"

// Geiger tube menu items
#define STRING_TUBE_TYPE "Buistype"
#define STRING_SENSITIVITY "Gevoeligheid"
#define STRING_DEAD_TIME_COMPENSATION "Dode-tijdcompensatie"
#define STRING_HVPROFILE "HV-profiel"

// Geiger tube type strings
#define STRING_J305 "J305"
#define STRING_M4011 "M4011"
#define STRING_J321 "J321"
#define STRING_HH614 "HH614"
#define STRING_SBM20 "SBM20"
#define STRING_SI3BG "SI3BG"
#define STRING_LND7317 "LND 7317"

// Geiger tube sensitivity strings
#define STRING_TUBE_DEFAULT "Buis standaard"

// HV profile menu items
#define STRING_FACTORY_DEFAULT "Fabrieksstandaard"
#define STRING_ACCURACY "Nauwkeurigheid"
#define STRING_ENERGY_SAVING "Energiezuinig"
#define STRING_CUSTOM "Aangepast"

// Custom HV profile menu items
#define STRING_PWMFREQUENCY "PWM-frequentie"
#define STRING_PWMDUTY_CYCLE "PWM-inschakelduur"

// Data log menu items
#define STRING_LOGGING_MODE "Logmodus"
#define STRING_RESET "Reset"

// Data log options menu items
#define STRING_EVERY_HOUR "Elk uur"
#define STRING_EVERY10_MINUTES "Elke 10 minuten"
#define STRING_EVERY_MINUTE "Elke minuut"
#define STRING_EVERY10_SECONDS "Elke 10 seconden"
#define STRING_EVERY_SECOND "Elke seconde"

// Display menu items
#define STRING_THEME "Thema"
#define STRING_BRIGHTNESS "Helderheid"
#define STRING_CONTRAST "Contrast"
#define STRING_SLEEP "Slaap"

// Display theme menu items
#define STRING_THEME_DAY "Dag"
#define STRING_THEME_DUSK "Schemer"
#define STRING_THEME_NIGHT "Nacht"

// Display contrast menu items prefix (followed by a number from 1 to 8)
#define STRING_CONTRAST_LEVEL "Niveau"

// Display sleep menu items
#define STRING_ALWAYS_OFF "Altijd uit"
#define STRING_ALWAYS_ON "Altijd aan"

// Sound menu items
#define STRING_PULSESTYLE "Pulsstijl"
#define STRING_PULSEVOLUME "Pulsvolume"
#define STRING_ALERTSTYLE "Waarschuwingsstijl"
#define STRING_ALERTVOLUME "Waarschuwingsvolume"
#define STRING_VOICEVOLUME "Stemvolume"

// Sound alert style menu items
#define STRING_SHORT "Kort"
#define STRING_LONG "Lang"

// Sound pulses menu items
#define STRING_CLICKS "Klikken"
#define STRING_CHIRPS "Piepen"
#define STRING_BEEPS "Biepen"

// Time and date menu items
#define STRING_TIME_ZONE "Tijdzone"
#define STRING_YEAR "Jaar"
#define STRING_MONTH "Maand"
#define STRING_DAY "Dag"
#define STRING_HOUR "Uur"
#define STRING_MINUTE "Minuut"
#define STRING_TIME_FORMAT "Tijdformaat"

// Time zone menu items
#define STRING_UTCMINUS "UTC-"
#define STRING_UTCPLUS "UTC+"

// Hour menu items
#define STRING_AM "AM"
#define STRING_PM "PM"

// Time format menu items
#define STRING_24_HOUR "24-uurs"
#define STRING_12_HOUR "12-uurs"

// Power menu items
#define STRING_BATTERY "Batterij"
#define STRING_USB_AUTOPOWER_ON "USB auto inschakelen"

// Battery type menu items
#define STRING_NI_MH "Ni-MH"
#define STRING_ALKALINE "Alkaline"

// Random generator menu items
#define STRING_ASCII "ASCII"
#define STRING_ALPHANUMERIC "Alfanumeriek"
#define STRING_HEXADECIMAL "Hexadecimaal"
#define STRING_DECIMAL "Decimaal"
#define STRING_BINARY "Binair"
#define STRING_100_SIDED_DIE "100-zijdige dobbelsteen (0-99)"
#define STRING_20_SIDED_DIE "20-zijdige dobbelsteen"
#define STRING_12_SIDED_DIE "12-zijdige dobbelsteen"
#define STRING_10_SIDED_DIE "10-zijdige dobbelsteen (0-9)"
#define STRING_8_SIDED_DIE "8-zijdige dobbelsteen"
#define STRING_6_SIDED_DIE "6-zijdige dobbelsteen"
#define STRING_4_SIDED_DIE "4-zijdige dobbelsteen"
#define STRING_COIN_FLIP "Munt opgooien (0-1)"

// Game menu items
#define STRING_PLAY_WHITE "Speel wit"
#define STRING_PLAY_BLACK "Speel zwart"
#define STRING_CONTINUE_GAME "Ga verder met spel"
#define STRING_NEW_GAME "Nieuw spel"
#define STRING_STRENGTH "Sterkte"

// Game strength menu items prefix (followed by a number from 1 to 8)
#define STRING_GAME_LEVEL "Niveau"

// Statistics view items
#define STRING_TUBE_LIFE "Levensduur buis"
#define STRING_TUBE "Buis"
#define STRING_LIFE "Levensduur"
#define STRING_DEAD_TIME "Dode tijd"
#define STRING_DEVICE_ID "Apparaat-ID"
#define STRING_DEVICE "Apparaat"
#define STRING_ID "ID"
