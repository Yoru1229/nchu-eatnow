# NCHU Eat-Now 2.1 — Final Edition

**Find Food. Save Time. Eat Now.**

A bilingual restaurant search and recommendation system for students at
National Chung Hsing University (NCHU), Taichung, Taiwan.

## Requirements

- C++17, GCC or MinGW
- Code::Blocks (optional)
- Python 3.9+ (only for the website / data tools; not needed to run the C++ program)

## Build and Run

Code::Blocks: open `eatnow.cbp`, then Build and Run.

Command line:

    g++ -std=c++17 -O2 -Wall -Wextra *.cpp -o eatnow

or `make`. On Windows you can double-click `Start_English.bat` or
`Start_Chinese.bat` after compiling.

## Commands

    eatnow --en       English (default)
    eatnow --zh       Traditional Chinese
    eatnow --test     Run the built-in self tests
    eatnow --plain    Disable colors

## What is new in 2.1

- **Surprise Me!** has three modes: Quick Pick (no questions), Smart Pick
  (budget and preferences, no sorting question) and Favorite Pick.
- Every result list is a compact table and can be re-sorted at any time with `S`.
- Public notes no longer show internal maintenance text. English mode shows
  English notes only; internal records live in the `internal_note` column.
- New area **NCHU Campus** for restaurants located inside the university.
- Restaurants whose data still needs checking are labelled **Check info**.
- Query logic moved into its own module (`query.cpp`) with automated tests.
- Clear messages for invalid input; unknown addresses show "Unknown";
  at most 8 data warnings are printed at startup.
- Website JSON uses real numbers and `null` instead of strings.

## Project Structure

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
    docs/           static website (GitHub Pages)
    tools/          clean_data.py, export_web.py, index_template.html
    reports/        data quality reports
    original_data/  untouched copy of the original data
    legacy/         old 1.0 interface code (not compiled)

## Data

- Restaurants: 169
- Opening-hour records: 1401
- Marked as verified in the original dataset: 30
- Flagged "needs further checking": 25

Verification flags are inherited from the original dataset and do not
guarantee current opening hours. English restaurant names may be
descriptive translations rather than official business names.

Useful CSV columns: `note` (Chinese public note), `note_en` (English public
note), `internal_note` (maintenance log, never shown to users),
`last_verified`, `verification_method`, `review_required`.

`last_verified` is intentionally empty until someone really checks a
restaurant. Fill it in only with a real date. Suggested methods:
`Field visit`, `Phone confirmation`, `Google Maps`, `Official website`,
`Official social media`.

## Updating the Restaurant Database

1. Edit `data/restaurants.csv` and `data/hours.csv`.
2. Restart the C++ program to load the new data.
3. Optional: `py tools/clean_data.py` refreshes `reports/` and the
   `review_required` flags.

## Rebuilding the Website

The website is a static snapshot. After changing the CSV files run, from the
project root:

    py tools/export_web.py

This regenerates `docs/index.html` and `docs/restaurants.json`.

## Deployment

Push the project to GitHub, then choose **Settings > Pages > main branch >
/docs**. GitHub Pages will publish the static website.

## Quality Reports

- `reports/data_audit.csv` all detected data issues
- `reports/verification_todo.csv` priority checklist with Google Maps search
  links (search shortcuts only; they are not verification results)
- `reports/changes.csv` every automatic change made to the data
- `reports/rejected_hours.csv` opening hours that were rejected

## Limitations

- Opening hours and prices can change; always check before visiting.
- Excluded restaurants are only remembered during the current session.
- The website is a snapshot and does not update automatically.
