/*
 * Rad Pro
 * UI strings: German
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
#define STRING_COUNT "Imp"
#define STRING_COUNTS "Imp"

// Time strings
#define STRING_24_HOURS "24 Stunden"
#define STRING_12_HOURS "12 Stunden"
#define STRING_6_HOURS "6 Stunden"
#define STRING_3_HOURS "3 Stunden"
#define STRING_1_HOUR "1 Stunde"
#define STRING_30_MINUTES "30 Minuten"
#define STRING_10_MINUTES "10 Minuten"
#define STRING_5_MINUTES "5 Minuten"
#define STRING_2_MINUTES "2 Minuten"
#define STRING_1_MINUTE "1 Minute"
#define STRING_30_SECONDS "30 Sekunden"
#define STRING_10_SECONDS "10 Sekunden"
#define STRING_5_SECONDS "5 Sekunden"
#define STRING_1_SECOND "1 Sekunde"

// Strength strings
#define STRING_OFF "Aus"
#define STRING_VERY_LOW "Sehr niedrig"
#define STRING_LOW "Niedrig"
#define STRING_MEDIUM "Mittel"
#define STRING_HIGH "Hoch"

// Firmware checksum failure notification
#define STRING_SPLASH_FIRMWARE_CHECKSUM_FAILURE "WARNUNG\n\nFirmware-\tPrüfsummenfehler."

// Shown while the firmware is being updated
#define STRING_SPLASH_UPDATE_MODE "Update-Modus"

// Custom HV profile notification
#define STRING_NOTIFICATION_HVCUSTOM "WARNUNG\n\nFalsche Werte können das Gerät beschädigen."

// Data log reset notification
#define STRING_NOTIFICATION_DATALOG_RESET_CONFIRM "Datenprotokoll zurücksetzen?\n\nAlle Einträge werden gelöscht."

// Data log reset success notification
#define STRING_NOTIFICATION_DATALOG_RESET_SUCCESS "ERFOLG\n\nDatenprotokoll wurde zurückgesetzt."

// Dose reset notification
#define STRING_NOTIFICATION_DOSE_RESET_CONFIRM "Dosis zurücksetzen?"

// Measurements title strings
#define STRING_INSTANTANEOUS "Momentan"
#define STRING_AVERAGE "Durchschnitt"
#define STRING_CUMULATIVE "Kumulativ"
#define STRING_HISTORY "Verlauf"
#define STRING_ELECTRIC_FIELD "Elektrisches Feld"
#define STRING_MAGNETIC_FIELD "Magnetisches Feld"

// Measurements secondary view strings
#define STRING_TIME "Zeit"
#define STRING_MAX "Max"
#define STRING_RATE "Zählrate"
#define STRING_DOSE "Dosis"

// Measurements info strings
#define STRING_ALERT_FAULT "FEHLER"
#define STRING_ALERT_DONE "FERTIG"

// History period strings
#define STRING_HISTORY_10_MINUTES "10 Min"
#define STRING_HISTORY_1_HOUR "1 Std"
#define STRING_HISTORY_1_DAY "1 T"
#define STRING_HISTORY_1_WEEK "1 W"
#define STRING_HISTORY_1_MONTH "1 Mo"
#define STRING_HISTORY_1_YEAR "1 J"

// Apps menu items
#define STRING_EMF_METER "EMF-Messgerät"
#define STRING_CLOUD_CHAMBER "Nebelkammer"
#define STRING_INTERVALS "Intervalle"

// Settings menu items
#define STRING_SETTINGS "Einstellungen"
#define STRING_PULSES "Impulse"
#define STRING_ALERTS "Alarme"
#define STRING_MEASUREMENTS "Messungen"
#define STRING_GEIGER_TUBE "Zählrohr"
#define STRING_DATALOG "Datenprotokoll"
#define STRING_DISPLAY "Anzeige"
#define STRING_DATE_AND_TIME "Datum und Uhrzeit"
#define STRING_POWER "Energie"
#define STRING_RANDOM_GENERATOR "Zufallsgenerator"
#define STRING_GAME "Schach"
#define STRING_STATISTICS "Statistiken"

// Pulses menu items
#define STRING_SOUND "Ton"
#define STRING_VOICE "Stimme"
#define STRING_VIBRATION "Vibration"
#define STRING_PULSE_LED "Impuls-LED"
#define STRING_DISPLAY_FLASH "Anzeigeblinken"
#define STRING_THRESHOLD "Schwelle"

// Alerts menu items
#define STRING_INDICATION "Anzeige"
#define STRING_RATE_WARNING "Zählratenwarnung"
#define STRING_RATE_ALARM "Zählratenalarm"
#define STRING_DOSE_WARNING "Dosiswarnung"
#define STRING_DOSE_ALARM "Dosisalarm"
#define STRING_ELECTRIC_FIELD_ALARM "Alarm für elektrisches Feld"
#define STRING_MAGNETIC_FIELD_ALARM "Alarm für magnetisches Feld"

// Measurements menu items
#define STRING_SOURCE_COMPENSATION "Quellenkompensation"
#define STRING_DOSE_UNITS "Dosiseinheiten"
#define STRING_SECONDARY_DOSE_UNITS "Sekundäre Dosiseinheiten"
#define STRING_MAGNETIC_FIELD_UNITS "Magnetfeldeinheiten"

// Source menu compensation items
#define STRING_CS137 "Keine (Cs-137)"
#define STRING_CO60 "Co-60"
#define STRING_TC99M "Tc-99m"
#define STRING_I131 "I-131"
#define STRING_LU177 "Lu-177"
#define STRING_AM241 "Am-241"
#define STRING_RADIUM "Radium"
#define STRING_URANIUM_ORE "Uranerz"
#define STRING_URANIUM_GLASS "Uranglas"
#define STRING_DEPLETED_URANIUM "Abgereichertes Uran"
#define STRING_THORIUM_ORE "Thoriumerz"
#define STRING_XRAYS "Röntgen (60 kV)"
#define STRING_K40 "K-40"
#define STRING_BACKGROUND_RADIATION "Hintergrundstrahlung"

// Instantaneous menu items
#define STRING_ADAPTIVE_FAST "Adaptiv schnell"
#define STRING_ADAPTIVE_PRECISION "Adaptiv präzise"

// Average menu items
#define STRING_UNLIMITED "Unbegrenzt"
#define STRING_50_CONFIDENCE "±50% Konfidenz"
#define STRING_20_CONFIDENCE "±20% Konfidenz"
#define STRING_10_CONFIDENCE "±10% Konfidenz"
#define STRING_5_CONFIDENCE "±5% Konfidenz"
#define STRING_2_CONFIDENCE "±2% Konfidenz"
#define STRING_1_CONFIDENCE "±1% Konfidenz"

// Geiger tube menu items
#define STRING_TUBE_TYPE "Zählrohrtyp"
#define STRING_SENSITIVITY "Empfindlichkeit"
#define STRING_DEAD_TIME_COMPENSATION "Totzeitkompensation"
#define STRING_HVPROFILE "HV-Profil"

// Geiger tube type strings
#define STRING_J305 "J305"
#define STRING_M4011 "M4011"
#define STRING_J321 "J321"
#define STRING_HH614 "HH614"
#define STRING_SBM20 "SBM20"
#define STRING_SI3BG "SI3BG"
#define STRING_LND7317 "LND 7317"

// Geiger tube sensitivity strings
#define STRING_TUBE_DEFAULT "Zählrohrstandard"

// HV profile menu items
#define STRING_FACTORY_DEFAULT "Werkseinstellung"
#define STRING_ACCURACY "Genauigkeit"
#define STRING_ENERGY_SAVING "Energiesparend"
#define STRING_CUSTOM "Benutzerdefiniert"

// Custom HV profile menu items
#define STRING_PWMFREQUENCY "PWM-Frequenz"
#define STRING_PWMDUTY_CYCLE "PWM-Tastverhältnis"

// Data log menu items
#define STRING_LOGGING_MODE "Logmodus"
#define STRING_RESET "Zurücksetzen"

// Data log options menu items
#define STRING_EVERY_HOUR "Jede Stunde"
#define STRING_EVERY10_MINUTES "Alle 10 Minuten"
#define STRING_EVERY_MINUTE "Jede Minute"
#define STRING_EVERY10_SECONDS "Alle 10 Sekunden"
#define STRING_EVERY_SECOND "Jede Sekunde"

// Display menu items
#define STRING_THEME "Thema"
#define STRING_BRIGHTNESS "Helligkeit"
#define STRING_CONTRAST "Kontrast"
#define STRING_SLEEP "Ruhemodus"

// Display theme menu items
#define STRING_THEME_DAY "Tag"
#define STRING_THEME_DUSK "Dämmerung"
#define STRING_THEME_NIGHT "Nacht"

// Display contrast menu items prefix (followed by a number from 1 to 8)
#define STRING_CONTRAST_LEVEL "Stufe"

// Display sleep menu items
#define STRING_ALWAYS_OFF "Immer ausgeschaltet"
#define STRING_ALWAYS_ON "Immer eingeschaltet"

// Sound menu items
#define STRING_PULSESTYLE "Impulsstil"
#define STRING_PULSEVOLUME "Impulslautstärke"
#define STRING_ALERTSTYLE "Alarmstil"
#define STRING_ALERTVOLUME "Alarmlautstärke"
#define STRING_VOICEVOLUME "Sprachlautstärke"

// Sound alert style menu items
#define STRING_SHORT "Kurz"
#define STRING_LONG "Lang"

// Sound pulses menu items
#define STRING_CLICKS "Knacken"
#define STRING_CHIRPS "Zirpen"
#define STRING_BEEPS "Piepsen"

// Time and date menu items
#define STRING_TIME_ZONE "Zeitzone"
#define STRING_YEAR "Jahr"
#define STRING_MONTH "Monat"
#define STRING_DAY "Tag"
#define STRING_HOUR "Stunde"
#define STRING_MINUTE "Minute"
#define STRING_TIME_FORMAT "Zeitformat"

// Time zone menu items
#define STRING_UTCMINUS "UTC-"
#define STRING_UTCPLUS "UTC+"

// Hour menu items
#define STRING_AM "AM"
#define STRING_PM "PM"

// Time format menu items
#define STRING_24_HOUR "24-Stunden"
#define STRING_12_HOUR "12-Stunden"

// Power menu items
#define STRING_BATTERY "Batterie"
#define STRING_USB_AUTOPOWER_ON "USB Auto-Einschaltung"

// Battery type menu items
#define STRING_NI_MH "Ni-MH"
#define STRING_ALKALINE "Alkali-Mangan"

// Random generator menu items
#define STRING_ASCII "ASCII"
#define STRING_ALPHANUMERIC "Alphanumerisch"
#define STRING_HEXADECIMAL "Hexadezimal"
#define STRING_DECIMAL "Dezimal"
#define STRING_BINARY "Binär"
#define STRING_100_SIDED_DIE "100-seitiger Würfel (0-99)"
#define STRING_20_SIDED_DIE "20-seitiger Würfel"
#define STRING_12_SIDED_DIE "12-seitiger Würfel"
#define STRING_10_SIDED_DIE "10-seitiger Würfel (0-9)"
#define STRING_8_SIDED_DIE "8-seitiger Würfel"
#define STRING_6_SIDED_DIE "6-seitiger Würfel"
#define STRING_4_SIDED_DIE "4-seitiger Würfel"
#define STRING_COIN_FLIP "Münzwurf (0-1)"

// Game menu items
#define STRING_PLAY_WHITE "Weiß spielen"
#define STRING_PLAY_BLACK "Schwarz spielen"
#define STRING_CONTINUE_GAME "Spiel fortsetzen"
#define STRING_NEW_GAME "Neues Spiel"
#define STRING_STRENGTH "Stärke"

// Game strength menu items prefix (followed by a number from 1 to 8)
#define STRING_GAME_LEVEL "Stufe"

// Statistics view items
#define STRING_TUBE_LIFE "Zählrohr"
#define STRING_TUBE "Zählrohr"
#define STRING_LIFE "Laufzeit"
#define STRING_DEAD_TIME "Totzeit"
#define STRING_DEVICE_ID "Geräte-ID"
#define STRING_DEVICE "Gerät"
#define STRING_ID "ID"
