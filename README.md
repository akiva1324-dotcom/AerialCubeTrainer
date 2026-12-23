# AerialCubeTrainer — פלאגין BakkesMod לאימון שליטת אריאל

מסלול אימון בסיסי לשליטת אריאל ברוקט ליג:

- הרכב נמצא בתוך **קוביה** מצוירת באמצע המגרש, והפלאגין שומר אותו בתוכה.
- **מכשולים באים מולך** (בלוקים, מוטות אופקיים ומוטות אנכיים) — צריך להזיז את הרכב באוויר ולהתחמק מהם.
- כל התחמקות מעלה ניקוד ורצף (streak) ומגבירה מעט את המהירות. פגיעה מאפסת את הרצף ומחזירה אותך למרכז הקוביה.
- **נעילת רכב בפוזיציה**: אפשר לנעול את הרכב במקום — או רק את המיקום (הסיבוב נשאר חופשי, מצוין לאימון אוריינטציה באריאל) או את המיקום והסיבוב יחד. גם בזמן נעילה המכשולים ממשיכים לבוא והניקוד ממשיך להיספר — הרכב פשוט לא יכול לזוז, אז פגיעה מאפסת רצף אבל הרכב נשאר נעול במקום. אפשר לשנות בהגדרות כך שהמכשולים יעצרו בזמן נעילה.
- עזרת ריחוף (hover assist) מבטלת את הכבידה, כדי שתתמקד בשליטה ולא בנפילה. אפשר לכבות כשמתקדמים.

## חשוב לדעת

מאז אפריל 2026, BakkesMod עובד רק כש־Easy Anti-Cheat כבוי — כלומר ב־Free Play, אימון ואופליין, לא במשחקים אונליין. הפלאגין הזה מיועד ל־Free Play בלבד.

## בנייה (Build)

צריך Windows עם Visual Studio (כולל כלי C++) ו־BakkesMod מותקן (ה־SDK מגיע איתו, בדרך כלל ב־`%APPDATA%\bakkesmod\bakkesmod\bakkesmodsdk`).

1. פתח את **x64 Native Tools Command Prompt for VS**.
2. עבור לתיקיית הפלאגין והרץ:

```bat
build.bat
```

אם ה־SDK לא נמצא במיקום הרגיל:

```bat
set BAKKESMOD_SDK=C:\path\to\bakkesmodsdk
build.bat
```

אפשר גם לבנות עם CMake:

```bat
cmake -B build -A x64
cmake --build build --config Release
```

## התקנה

1. העתק את `AerialCubeTrainer.dll` ל־`%APPDATA%\bakkesmod\bakkesmod\plugins\`
2. העתק את `AerialCubeTrainer.set` ל־`%APPDATA%\bakkesmod\bakkesmod\plugins\settings\` (כדי שיופיע בתפריט F2 תחת Plugins)
3. הפעל את רוקט ליג בלי EAC, היכנס ל־**Free Play**, פתח קונסול BakkesMod (F6) והרץ:

```
plugin load AerialCubeTrainer
aerialcube_start
```

## פקודות

| פקודה | מה היא עושה |
|---|---|
| `aerialcube_start` | מתחיל את המסלול וממקם את הרכב במרכז הקוביה |
| `aerialcube_stop` | עוצר את המסלול |
| `aerialcube_toggle` | מתחיל/עוצר |
| `aerialcube_reset` | מאפס ניקוד ומחזיר את הרכב למרכז |
| `aerialcube_lock_position` | נועל/משחרר את הרכב במיקום הנוכחי (סיבוב חופשי) |
| `aerialcube_lock_pose` | נועל/משחרר מיקום + סיבוב |
| `aerialcube_lock_center` | נועל את הרכב במרכז הקוביה (סיבוב חופשי) |
| `aerialcube_save_position` | שומר את המיקום/סיבוב הנוכחי כיעד נעילה |
| `aerialcube_unlock` | משחרר נעילה |

### מקשי קיצור מומלצים

בקונסול של BakkesMod:

```
bind F7 aerialcube_toggle
bind F8 aerialcube_lock_position
bind F9 aerialcube_lock_pose
bind F10 aerialcube_reset
```

## הגדרות (CVars / תפריט F2)

| הגדרה | ברירת מחדל | הסבר |
|---|---|---|
| `aerialcube_obstacle_speed` | 900 | מהירות מכשולים התחלתית (uu/s) |
| `aerialcube_spawn_interval` | 1.6 | שניות בין מכשולים |
| `aerialcube_speed_growth` | 12 | תוספת מהירות לכל התחמקות |
| `aerialcube_cube_half_size` | 700 | חצי־גודל הקוביה (צלע = פי 2) |
| `aerialcube_hover_assist` | 1 | ביטול כבידה |
| `aerialcube_reset_on_hit` | 1 | חזרה למרכז אחרי פגיעה |
| `aerialcube_lock_pauses_obstacles` | 0 | עצירת מכשולים בזמן נעילה (כבוי = מכשולים ממשיכים גם בנעילה) |
| `aerialcube_lock_mode` | 0 | 0=כבוי, 1=נעילת מיקום, 2=נעילת מיקום+סיבוב |

למתחילים: מהירות 700, מרווח 2.2 שניות. כשזה קל — העלה מהירות, הקטן מרווח, וכבה את עזרת הריחוף.
