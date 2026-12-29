/*
 * Rad Pro
 * UI strings: Slovenian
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
#define STRING_24_HOURS "24 ur"
#define STRING_12_HOURS "12 ur"
#define STRING_6_HOURS "6 ur"
#define STRING_3_HOURS "3 ure"
#define STRING_1_HOUR "1 ura"
#define STRING_30_MINUTES "30 minut"
#define STRING_10_MINUTES "10 minut"
#define STRING_5_MINUTES "5 minut"
#define STRING_2_MINUTES "2 minuti"
#define STRING_1_MINUTE "1 minuta"
#define STRING_30_SECONDS "30 sekund"
#define STRING_10_SECONDS "10 sekund"
#define STRING_5_SECONDS "5 sekund"
#define STRING_1_SECOND "1 sekunda"

// Strength strings
#define STRING_OFF "Izklopljeno"
#define STRING_VERY_LOW "Zelo nizka"
#define STRING_LOW "Nizka"
#define STRING_MEDIUM "Srednja"
#define STRING_HIGH "Visoka"

// Firmware checksum failure notification
#define STRING_SPLASH_FIRMWARE_CHECKSUM_FAILURE "OPOZORILO\n\nNapaka kontrolne vsote vdelane programske opreme."

// Shown while the firmware is being updated
#define STRING_SPLASH_UPDATE_MODE "Način posodabljanja"

// Custom HV profile notification
#define STRING_NOTIFICATION_HVCUSTOM "OPOZORILO\n\nNapačne vrednosti lahko poškodujejo napravo."

// Data log reset notification
#define STRING_NOTIFICATION_DATALOG_RESET_CONFIRM "Ponastaviti dnevnik podatkov?\n\nVsi zapisi bodo izbrisani."

// Data log reset success notification
#define STRING_NOTIFICATION_DATALOG_RESET_SUCCESS "USPEH\n\nDnevnik podatkov je bil ponastavljen."

// Dose reset notification
#define STRING_NOTIFICATION_DOSE_RESET_CONFIRM "Ponastaviti dozo?"

// Measurements title strings
#define STRING_INSTANTANEOUS "Trenutno"
#define STRING_AVERAGE "Povprečno"
#define STRING_CUMULATIVE "Kumulativno"
#define STRING_HISTORY "Zgodovina"
#define STRING_ELECTRIC_FIELD "Električno polje"
#define STRING_MAGNETIC_FIELD "Magnetno polje"

// Measurements secondary view strings
#define STRING_TIME "Čas"
#define STRING_MAX "Max"
#define STRING_RATE "Hitrost"
#define STRING_DOSE "Doza"

// Measurements info strings
#define STRING_ALERT_FAULT "NAPAKA"
#define STRING_ALERT_DONE "KONČANO"

// History period strings
#define STRING_HISTORY_10_MINUTES "10 min"
#define STRING_HISTORY_1_HOUR "1 h"
#define STRING_HISTORY_1_DAY "1 d"
#define STRING_HISTORY_1_WEEK "1 t"
#define STRING_HISTORY_1_MONTH "1 m"
#define STRING_HISTORY_1_YEAR "1 l"

// Apps menu items
#define STRING_EMF_METER "Merilnik EMF"
#define STRING_CLOUD_CHAMBER "Meglična celica"
#define STRING_INTERVALS "Intervali"

// Settings menu items
#define STRING_SETTINGS "Nastavitve"
#define STRING_PULSES "Impulzi"
#define STRING_ALERTS "Opozorila"
#define STRING_MEASUREMENTS "Meritve"
#define STRING_GEIGER_TUBE "Geigerjeva cev"
#define STRING_DATALOG "Dnevnik podatkov"
#define STRING_DISPLAY "Zaslon"
#define STRING_DATE_AND_TIME "Datum in čas"
#define STRING_POWER "Napajanje"
#define STRING_RANDOM_GENERATOR "Naključni generator"
#define STRING_GAME "Šah"
#define STRING_STATISTICS "Statistika"

// Pulses menu items
#define STRING_SOUND "Zvok"
#define STRING_VOICE "Glas"
#define STRING_VIBRATION "Vibracija"
#define STRING_PULSE_LED "Impulzna LED"
#define STRING_DISPLAY_FLASH "Utrip zaslona"
#define STRING_THRESHOLD "Prag"

// Alerts menu items
#define STRING_INDICATION "Indikacija"
#define STRING_RATE_WARNING "Opozorilo hitrosti"
#define STRING_RATE_ALARM "Alarm hitrosti"
#define STRING_DOSE_WARNING "Opozorilo doze"
#define STRING_DOSE_ALARM "Alarm doze"
#define STRING_ELECTRIC_FIELD_ALARM "Alarm električnega polja"
#define STRING_MAGNETIC_FIELD_ALARM "Alarm magnetnega polja"

// Measurements menu items
#define STRING_SOURCE_COMPENSATION "Komp. vira"
#define STRING_DOSE_UNITS "Enote doze"
#define STRING_SECONDARY_DOSE_UNITS "Sekundarne enote doze"
#define STRING_MAGNETIC_FIELD_UNITS "Enote magnetnega polja"

// Source menu compensation items
#define STRING_CS137 "Brez (Cs-137)"
#define STRING_CO60 "Co-60"
#define STRING_TC99M "Tc-99m"
#define STRING_I131 "I-131"
#define STRING_LU177 "Lu-177"
#define STRING_AM241 "Am-241"
#define STRING_RADIUM "Radij"
#define STRING_URANIUM_ORE "Uranova ruda"
#define STRING_URANIUM_GLASS "Uranovo steklo"
#define STRING_DEPLETED_URANIUM "Osiromašeni uran"
#define STRING_THORIUM_ORE "Torijeva ruda"
#define STRING_XRAYS "Rentgen (60 kV)"
#define STRING_K40 "K-40"
#define STRING_BACKGROUND_RADIATION "Ozadje sevanja"

// Instantaneous menu items
#define STRING_ADAPTIVE_FAST "Prilagodljivo hitro"
#define STRING_ADAPTIVE_PRECISION "Prilagodljivo natančno"

// Average menu items
#define STRING_UNLIMITED "Neomejeno"
#define STRING_50_CONFIDENCE "±50% zaupanje"
#define STRING_20_CONFIDENCE "±20% zaupanje"
#define STRING_10_CONFIDENCE "±10% zaupanje"
#define STRING_5_CONFIDENCE "±5% zaupanje"
#define STRING_2_CONFIDENCE "±2% zaupanje"
#define STRING_1_CONFIDENCE "±1% zaupanje"

// Geiger tube menu items
#define STRING_TUBE_TYPE "Tip cevi"
#define STRING_SENSITIVITY "Občutljivost"
#define STRING_DEAD_TIME_COMPENSATION "Komp. mrtvega časa"
#define STRING_HVPROFILE "HV profil"

// Geiger tube type strings
#define STRING_J305 "J305"
#define STRING_M4011 "M4011"
#define STRING_J321 "J321"
#define STRING_HH614 "HH614"
#define STRING_SBM20 "SBM20"
#define STRING_SI3BG "SI3BG"
#define STRING_LND7317 "LND 7317"

// Geiger tube sensitivity strings
#define STRING_TUBE_DEFAULT "Privzeta cev"

// HV profile menu items
#define STRING_FACTORY_DEFAULT "Tovarniško privzeto"
#define STRING_ACCURACY "Natančnost"
#define STRING_ENERGY_SAVING "Varčevanje z energijo"
#define STRING_CUSTOM "Po meri"

// Custom HV profile menu items
#define STRING_PWMFREQUENCY "Frekvenca PWM"
#define STRING_PWMDUTY_CYCLE "Delovni cikel PWM"

// Data log menu items
#define STRING_LOGGING_MODE "Način beleženja"
#define STRING_RESET "Ponastavi"

// Data log options menu items
#define STRING_EVERY_HOUR "Vsako uro"
#define STRING_EVERY10_MINUTES "Vsakih 10 minut"
#define STRING_EVERY_MINUTE "Vsako minuto"
#define STRING_EVERY10_SECONDS "Vsakih 10 sekund"
#define STRING_EVERY_SECOND "Vsako sekundo"

// Display menu items
#define STRING_THEME "Tema"
#define STRING_BRIGHTNESS "Svetlost"
#define STRING_CONTRAST "Kontrast"
#define STRING_SLEEP "Spanje"

// Display theme menu items
#define STRING_THEME_DAY "Dan"
#define STRING_THEME_DUSK "Mrak"
#define STRING_THEME_NIGHT "Noč"

// Display contrast menu items prefix (followed by a number from 1 to 8)
#define STRING_CONTRAST_LEVEL "Raven"

// Display sleep menu items
#define STRING_ALWAYS_OFF "Vedno izklopljeno"
#define STRING_ALWAYS_ON "Vedno vklopljeno"

// Sound menu items
#define STRING_PULSESTYLE "Slog impulza"
#define STRING_PULSEVOLUME "Glasnost impulza"
#define STRING_ALERTSTYLE "Slog opozorila"
#define STRING_ALERTVOLUME "Glasnost opozorila"
#define STRING_VOICEVOLUME "Glasnost glasu"

// Sound alert style menu items
#define STRING_SHORT "Kratek"
#define STRING_LONG "Dolg"

// Sound pulses menu items
#define STRING_CLICKS "Kliki"
#define STRING_CHIRPS "Cvrčanje"
#define STRING_BEEPS "Piski"

// Time and date menu items
#define STRING_TIME_ZONE "Časovni pas"
#define STRING_YEAR "Leto"
#define STRING_MONTH "Mesec"
#define STRING_DAY "Dan"
#define STRING_HOUR "Ura"
#define STRING_MINUTE "Minuta"
#define STRING_TIME_FORMAT "Format časa"

// Time zone menu items
#define STRING_UTCMINUS "UTC-"
#define STRING_UTCPLUS "UTC+"

// Hour menu items
#define STRING_AM "AM"
#define STRING_PM "PM"

// Time format menu items
#define STRING_24_HOUR "24-urni"
#define STRING_12_HOUR "12-urni"

// Power menu items
#define STRING_BATTERY "Baterija"
#define STRING_USB_AUTOPOWER_ON "USB samodejni vklop"

// Battery type menu items
#define STRING_NI_MH "Ni-MH"
#define STRING_ALKALINE "Alkalna"

// Random generator menu items
#define STRING_ASCII "ASCII"
#define STRING_ALPHANUMERIC "Alfanumerično"
#define STRING_HEXADECIMAL "Heksadecimalno"
#define STRING_DECIMAL "Decimalno"
#define STRING_BINARY "Binarno"
#define STRING_100_SIDED_DIE "100-stranska kocka (0-99)"
#define STRING_20_SIDED_DIE "20-stranska kocka"
#define STRING_12_SIDED_DIE "12-stranska kocka"
#define STRING_10_SIDED_DIE "10-stranska kocka (0-9)"
#define STRING_8_SIDED_DIE "8-stranska kocka"
#define STRING_6_SIDED_DIE "6-stranska kocka"
#define STRING_4_SIDED_DIE "4-stranska kocka"
#define STRING_COIN_FLIP "Met kovanca (0-1)"

// Game menu items
#define STRING_PLAY_WHITE "Igraj belo"
#define STRING_PLAY_BLACK "Igraj črno"
#define STRING_CONTINUE_GAME "Nadaljuj igro"
#define STRING_NEW_GAME "Nova igra"
#define STRING_STRENGTH "Moč"

// Game strength menu items prefix (followed by a number from 1 to 8)
#define STRING_GAME_LEVEL "Raven"

// Statistics view items
#define STRING_TUBE_LIFE "Življenjska doba"
#define STRING_TUBE "Cev"
#define STRING_LIFE "Doba"
#define STRING_DEAD_TIME "Mrtev čas"
#define STRING_DEVICE_ID "ID naprave"
#define STRING_DEVICE "Naprava"
#define STRING_ID "ID"
