# NCHU EatNow

**Find food. Save time. Eat now.**

A bilingual (中文 / English) restaurant finder for students at National Chung Hsing University (NCHU), Taichung, Taiwan. It helps you answer one question: *what should I eat today?*

**🌐 Live website:** https://YOUR-ACCOUNT.github.io/nchu-eatnow/
*(open it on your phone, no installation needed)*

[繁體中文說明](README_zh-TW.md)

---

## What it does

- **169 restaurants** in three areas: Near NCHU, Zhongxiao Night Market, and NCHU Campus
- Shows whether a restaurant is **open right now**, plus price range and opening hours
- **Surprise me**: can't decide? One tap picks a restaurant for you
- Filter by area, food type and price
- Switch between Chinese and English
- Works on phones, with dark mode

The project comes in two versions that share **one CSV dataset**:

| Version | Technology | Use |
|---|---|---|
| Website | HTML + JavaScript (static, GitHub Pages) | Everyday use on any phone or computer |
| Terminal program | C++17 | Search, recommendations, favorites, opening-hour logic, automated tests |

## Using the website

Open the link above, or scan the QR code in our presentation. Press **🎲 Surprise me** for a random pick, or use the filters to narrow things down. Tap a restaurant to see its address, phone number and weekly hours.

## Running the C++ version

Requirements: a C++17 compiler (GCC or MinGW). Python is **not** needed to run the program.

    make                      # or: g++ -std=c++17 -O2 -Wall -Wextra *.cpp -o eatnow
    ./eatnow --en             # English (default)
    ./eatnow --zh             # Traditional Chinese
    ./eatnow --test           # run the 63 built-in self tests
    ./eatnow --plain          # disable colors

On Windows you can compile with Code::Blocks (`eatnow.cbp`) and then double-click `Start_English.bat` or `Start_Chinese.bat`.

## Project structure

    main.cpp        start-up and main menu
    features.*      search wizard, result table, details, random pick
    query.*         filtering and sorting logic (pure logic, unit tested)
    profile.*       favorites, exclusions, language preference
    language.*      English / Chinese display text
    ui.*            terminal input and output
    data.*          CSV loading
    schedule.*      opening-hour logic
    util.*          string and time helpers
    selftest.*      automated tests

    data/           restaurants.csv, hours.csv
    docs/           the website (served by GitHub Pages)
    tools/          clean_data.py, export_web.py, index_template.html
    reports/        data quality reports
    original_data/  untouched copy of the original data
    legacy/         old 1.0 interface code (not compiled)

## About the data (please read)

The restaurant data was collected from public online sources (articles, blogs, food sites) and cleaned by us. **It has not been checked by phone or on site.** Opening hours, prices and even locations can change, so please confirm with the restaurant before you go. The website says this on its home page.

Current status (December 2026):

| | Count |
|---|---|
| Restaurants | 169 |
| Opening-hour records | 1,401 |
| Marked as verified | 32 (30 inherited from the original dataset, 2 confirmed from official sources) |
| Flagged "needs review" | 39 |
| Checked against online sources, with a date | 29 (web check only, not phone or on-site) |

How we treat verification:

- `verified = 1` is only used when an **official source** (the restaurant's website, or the university's vendor list) backs the data.
- `last_verified` holds a real date only if someone actually checked. The `verification_method` column says how (for example "web check, not phone or on-site").
- When sources disagree, we keep the original value, flag the restaurant as `review_required`, and record the conflicting sources in `internal_note` (never shown to users).
- We **do not** delete a restaurant just because a web search finds nothing. Small stalls are often missing from the internet.

Useful CSV columns: `note` / `note_en` (public notes), `internal_note` (maintenance log), `last_verified`, `verification_method`, `review_required`.

English restaurant names may be descriptive translations rather than official business names.

## Updating the restaurant data

1. Edit `data/restaurants.csv` and `data/hours.csv`. Save as **CSV UTF-8**.
   - New restaurants get the next free ID (R170, R171, ...).
   - `area` and `food_type` must match existing values exactly.
   - `hours.csv` format: `restaurant_id,weekday,open,close` (weekday 1 = Monday, 7 = Sunday).
2. **C++ program:** just restart it to load the new data.
3. **Website:** regenerate the site files, then push to GitHub:

        py tools/export_web.py

   This rewrites `docs/index.html` and `docs/restaurants.json`. **Uploading only the CSV files does not update the website.**

> ⚠️ `py tools/clean_data.py` rewrites `data/restaurants.csv` and recalculates review flags. Back up `data/` before running it, or it may overwrite manual verification edits.

## Deploying to GitHub Pages

Push the project to GitHub, then go to **Settings → Pages**, choose the `main` branch and the `/docs` folder. The site appears at `https://YOUR-ACCOUNT.github.io/REPOSITORY-NAME/` after a minute or two.

## Testing

`./eatnow --test` runs 63 automated tests covering the query logic, opening-hour checks and data loading.

## Known limitations

- Data comes from the web and may be out of date; most restaurants have not been verified directly.
- Several restaurants still need checking: two pairs still share a phone number (R026/R097 and R031/R037), and R013 may have closed or changed its name. See `reports/verification_todo.csv`.
- Excluded restaurants in the C++ program are only remembered during the current session.
- The website is a snapshot and does not update by itself.
- The web version and the C++ version each contain their own filtering logic, so a rule change needs to be made in both.

## Team

[Group number] · [Member A] · [Member B] · [Member C]
