/*
 * Rad Pro
 * UI strings: Estonian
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
#define STRING_COUNT "imp"
#define STRING_COUNTS "imp"

// Time strings
#define STRING_24_HOURS "24 tundi"
#define STRING_12_HOURS "12 tundi"
#define STRING_6_HOURS "6 tundi"
#define STRING_3_HOURS "3 tundi"
#define STRING_1_HOUR "1 tund"
#define STRING_30_MINUTES "30 minutit"
#define STRING_10_MINUTES "10 minutit"
#define STRING_5_MINUTES "5 minutit"
#define STRING_2_MINUTES "2 minutit"
#define STRING_1_MINUTE "1 minut"
#define STRING_30_SECONDS "30 sekundit"
#define STRING_10_SECONDS "10 sekundit"
#define STRING_5_SECONDS "5 sekundit"
#define STRING_1_SECOND "1 sekund"

// Strength strings
#define STRING_OFF "Väljas"
#define STRING_VERY_LOW "Väga madal"
#define STRING_LOW "Madal"
#define STRING_MEDIUM "Keskmine"
#define STRING_HIGH "Kõrge"

// Firmware checksum failure notification
#define STRING_SPLASH_FIRMWARE_CHECKSUM_FAILURE "HOIATUS\n\nPüsivara kontrollsumma viga."

// Shown while the firmware is being updated
#define STRING_SPLASH_UPDATE_MODE "Värskendusrežiim"

// Custom HV profile notification
#define STRING_NOTIFICATION_HVCUSTOM "HOIATUS\n\nValed väärtused võivad seadet kahjustada."

// Data log reset notification
#define STRING_NOTIFICATION_DATALOG_RESET_CONFIRM "Lähtestada andmelogi?\n\nKõik kirjed kustutatakse."

// Data log reset success notification
#define STRING_NOTIFICATION_DATALOG_RESET_SUCCESS "ÕNNESTUS\n\nAndmelogi on lähtestatud."

// Dose reset notification
#define STRING_NOTIFICATION_DOSE_RESET_CONFIRM "Lähtestada doos?"

// Measurements title strings
#define STRING_INSTANTANEOUS "Hetkeline"
#define STRING_AVERAGE "Keskmine"
#define STRING_CUMULATIVE "Kumulatiivne"
#define STRING_HISTORY "Ajalugu"
#define STRING_ELECTRIC_FIELD "Elektriväli"
#define STRING_MAGNETIC_FIELD "Magnetväli"

// Measurements secondary view strings
#define STRING_TIME "Aeg"
#define STRING_MAX "Maks"
#define STRING_RATE "Kiirus"
#define STRING_DOSE "Doos"

// Measurements info strings
#define STRING_ALERT_FAULT "RIKE"
#define STRING_ALERT_DONE "VALMIS"

// History period strings
#define STRING_HISTORY_10_MINUTES "10 min"
#define STRING_HISTORY_1_HOUR "1 t"
#define STRING_HISTORY_1_DAY "1 p"
#define STRING_HISTORY_1_WEEK "1 näd"
#define STRING_HISTORY_1_MONTH "1 k"
#define STRING_HISTORY_1_YEAR "1 a"

// Apps menu items
#define STRING_EMF_METER "EMF-mõõtur"
#define STRING_CLOUD_CHAMBER "Udukamber"
#define STRING_INTERVALS "Intervallid"

// Settings menu items
#define STRING_SETTINGS "Seaded"
#define STRING_PULSES "Impulsid"
#define STRING_ALERTS "Häired"
#define STRING_MEASUREMENTS "Mõõtmised"
#define STRING_GEIGER_TUBE "Geigeri toru"
#define STRING_DATALOG "Andmelogi"
#define STRING_DISPLAY "Ekraan"
#define STRING_DATE_AND_TIME "Kuupäev ja kellaaeg"
#define STRING_POWER "Toide"
#define STRING_RANDOM_GENERATOR "Juhuarvugeneraator"
#define STRING_GAME "Male"
#define STRING_STATISTICS "Statistika"

// Pulses menu items
#define STRING_SOUND "Heli"
#define STRING_VOICE "Hääl"
#define STRING_VIBRATION "Vibratsioon"
#define STRING_PULSE_LED "Impulsi LED"
#define STRING_DISPLAY_FLASH "Ekraani välgatus"
#define STRING_THRESHOLD "Lävi"

// Alerts menu items
#define STRING_INDICATION "Märguanne"
#define STRING_RATE_WARNING "Kiiruse hoiatus"
#define STRING_RATE_ALARM "Kiiruse häire"
#define STRING_DOSE_WARNING "Doosi hoiatus"
#define STRING_DOSE_ALARM "Doosi häire"
#define STRING_ELECTRIC_FIELD_ALARM "Elektrivälja häire"
#define STRING_MAGNETIC_FIELD_ALARM "Magnetvälja häire"

// Measurements menu items
#define STRING_SOURCE_COMPENSATION "Allika kompensatsioon"
#define STRING_DOSE_UNITS "Doosiühikud"
#define STRING_SECONDARY_DOSE_UNITS "Teisesed doosiühikud"
#define STRING_MAGNETIC_FIELD_UNITS "Magnetvälja ühikud"

// Source menu compensation items
#define STRING_CS137 "Puudub (Cs-137)"
#define STRING_CO60 "Co-60"
#define STRING_TC99M "Tc-99m"
#define STRING_I131 "I-131"
#define STRING_LU177 "Lu-177"
#define STRING_AM241 "Am-241"
#define STRING_RADIUM "Raadium"
#define STRING_URANIUM_ORE "Uraanimaak"
#define STRING_URANIUM_GLASS "Uraaniklaas"
#define STRING_DEPLETED_URANIUM "Vaesestatud uraan"
#define STRING_THORIUM_ORE "Tooriumimaak"
#define STRING_XRAYS "Röntgen (60 kV)"
#define STRING_K40 "K-40"
#define STRING_BACKGROUND_RADIATION "Foonkiirgus"

// Instantaneous menu items
#define STRING_ADAPTIVE_FAST "Adaptiivne kiire"
#define STRING_ADAPTIVE_PRECISION "Adaptiivne täpne"

// Average menu items
#define STRING_UNLIMITED "Piiramatu"
#define STRING_50_CONFIDENCE "±50% usaldus"
#define STRING_20_CONFIDENCE "±20% usaldus"
#define STRING_10_CONFIDENCE "±10% usaldus"
#define STRING_5_CONFIDENCE "±5% usaldus"
#define STRING_2_CONFIDENCE "±2% usaldus"
#define STRING_1_CONFIDENCE "±1% usaldus"

// Geiger tube menu items
#define STRING_TUBE_TYPE "Toru tüüp"
#define STRING_SENSITIVITY "Tundlikkus"
#define STRING_DEAD_TIME_COMPENSATION "Surnud aja kompensatsioon"
#define STRING_HVPROFILE "HV-profiil"

// Geiger tube type strings
#define STRING_J305 "J305"
#define STRING_M4011 "M4011"
#define STRING_J321 "J321"
#define STRING_HH614 "HH614"
#define STRING_SBM20 "SBM20"
#define STRING_SI3BG "SI3BG"
#define STRING_LND7317 "LND 7317"

// Geiger tube sensitivity strings
#define STRING_TUBE_DEFAULT "Toru vaikeväärtus"

// HV profile menu items
#define STRING_FACTORY_DEFAULT "Tehaseseade"
#define STRING_ACCURACY "Täpsus"
#define STRING_ENERGY_SAVING "Energiasäästlik"
#define STRING_CUSTOM "Kohandatud"

// Custom HV profile menu items
#define STRING_PWMFREQUENCY "PWM-sagedus"
#define STRING_PWMDUTY_CYCLE "PWM-täitetegur"

// Data log menu items
#define STRING_LOGGING_MODE "Logimisrežiim"
#define STRING_RESET "Lähtesta"

// Data log options menu items
#define STRING_EVERY_HOUR "Iga tund"
#define STRING_EVERY10_MINUTES "Iga 10 minutit"
#define STRING_EVERY_MINUTE "Iga minut"
#define STRING_EVERY10_SECONDS "Iga 10 sekundit"
#define STRING_EVERY_SECOND "Iga sekund"

// Display menu items
#define STRING_THEME "Teema"
#define STRING_BRIGHTNESS "Heledus"
#define STRING_CONTRAST "Kontrastsus"
#define STRING_SLEEP "Unerežiim"

// Display theme menu items
#define STRING_THEME_DAY "Päev"
#define STRING_THEME_DUSK "Hämarik"
#define STRING_THEME_NIGHT "Öö"

// Display contrast menu items prefix (followed by a number from 1 to 8)
#define STRING_CONTRAST_LEVEL "Tase"

// Display sleep menu items
#define STRING_ALWAYS_OFF "Alati väljas"
#define STRING_ALWAYS_ON "Alati sees"

// Sound menu items
#define STRING_PULSESTYLE "Impulsi stiil"
#define STRING_PULSEVOLUME "Impulsi helitugevus"
#define STRING_ALERTSTYLE "Häire stiil"
#define STRING_ALERTVOLUME "Häire helitugevus"
#define STRING_VOICEVOLUME "Hääle helitugevus"

// Sound alert style menu items
#define STRING_SHORT "Lühike"
#define STRING_LONG "Pikk"

// Sound pulses menu items
#define STRING_CLICKS "Klõpsud"
#define STRING_CHIRPS "Siristused"
#define STRING_BEEPS "Piiksud"

// Time and date menu items
#define STRING_TIME_ZONE "Ajavöönd"
#define STRING_YEAR "Aasta"
#define STRING_MONTH "Kuu"
#define STRING_DAY "Päev"
#define STRING_HOUR "Tund"
#define STRING_MINUTE "Minut"
#define STRING_TIME_FORMAT "Ajavorming"

// Time zone menu items
#define STRING_UTCMINUS "UTC-"
#define STRING_UTCPLUS "UTC+"

// Hour menu items
#define STRING_AM "AM"
#define STRING_PM "PM"

// Time format menu items
#define STRING_24_HOUR "24-tunnine"
#define STRING_12_HOUR "12-tunnine"

// Power menu items
#define STRING_BATTERY "Aku"
#define STRING_USB_AUTOPOWER_ON "USB automaatkäivitus"

// Battery type menu items
#define STRING_NI_MH "Ni-MH"
#define STRING_ALKALINE "Leelispatarei"

// Random generator menu items
#define STRING_ASCII "ASCII"
#define STRING_ALPHANUMERIC "Tähtnumbriline"
#define STRING_HEXADECIMAL "Kuueteistkümnend"
#define STRING_DECIMAL "Kümnend"
#define STRING_BINARY "Kahend"
#define STRING_100_SIDED_DIE "100-tahuline täring (0-99)"
#define STRING_20_SIDED_DIE "20-tahuline täring"
#define STRING_12_SIDED_DIE "12-tahuline täring"
#define STRING_10_SIDED_DIE "10-tahuline täring (0-9)"
#define STRING_8_SIDED_DIE "8-tahuline täring"
#define STRING_6_SIDED_DIE "6-tahuline täring"
#define STRING_4_SIDED_DIE "4-tahuline täring"
#define STRING_COIN_FLIP "Mündivise (0-1)"

// Game menu items
#define STRING_PLAY_WHITE "Mängi valgetega"
#define STRING_PLAY_BLACK "Mängi mustadega"
#define STRING_CONTINUE_GAME "Jätka mängu"
#define STRING_NEW_GAME "Uus mäng"
#define STRING_STRENGTH "Tugevus"

// Game strength menu items prefix (followed by a number from 1 to 8)
#define STRING_GAME_LEVEL "Tase"

// Statistics view items
#define STRING_TUBE_LIFE "Toru eluiga"
#define STRING_TUBE "Toru"
#define STRING_LIFE "Eluiga"
#define STRING_DEAD_TIME "Surnud aeg"
#define STRING_DEVICE_ID "Seadme ID"
#define STRING_DEVICE "Seade"
#define STRING_ID "ID"
