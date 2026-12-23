# בניית הפלאגין בענן עם GitHub — בלי להתקין כלום

הרעיון: מעלים את הקוד ל־GitHub, והמחשבים של GitHub מקמפלים אותו ל־DLL בשבילך. בחינם.

## שלבים

1. היכנס ל־https://github.com ופתח חשבון חינמי (אם אין לך).
2. לחץ על **New repository**, תן שם: `AerialCubeTrainer`, ולחץ **Create repository**.
3. במסך שנפתח לחץ על הקישור **uploading an existing file**.
4. חלץ את קובץ ה־ZIP שקיבלת, וגרור לחלון ההעלאה את **כל** הקבצים והתיקיות שבתוכו — כולל תיקיית `.github` (היא חשובה! היא זו שאומרת ל־GitHub איך לקמפל).
5. לחץ **Commit changes**.
6. עבור ללשונית **Actions** למעלה. הבנייה אמורה להתחיל לבד; אם לא, בחר **Build AerialCubeTrainer** ולחץ **Run workflow**.
7. חכה כמה דקות עד שתופיע וי ירוק ✅. לחץ על הריצה, וגלול למטה ל־**Artifacts** — הורד את `AerialCubeTrainer`.
8. בתוך הקובץ שהורדת יש `AerialCubeTrainer.dll` ו־`AerialCubeTrainer.set`.

## התקנה במשחק

1. העתק את `AerialCubeTrainer.dll` ל־`%APPDATA%\bakkesmod\bakkesmod\plugins\`
2. העתק את `AerialCubeTrainer.set` ל־`%APPDATA%\bakkesmod\bakkesmod\plugins\settings\`
3. הפעל רוקט ליג בלי Easy Anti-Cheat, היכנס ל־Free Play, פתח קונסול BakkesMod (F6) והרץ:

```
plugin load AerialCubeTrainer
aerialcube_start
```

אם הבנייה נכשלת (איקס אדום), לחץ על הריצה, פתח את השלב שנכשל, והעתק את הודעת השגיאה — שלח אותה ל־Muse והוא יתקן.
