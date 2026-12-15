#!/usr/bin/env python3
"""
把 data/restaurants.csv 與 data/hours.csv 匯出成網站資料。

用法（在專案根目錄）：  py tools/export_web.py
產生：  docs/index.html、docs/restaurants.json
需要：  Python 3.9 以上（C++ 程式本身不需要 Python）
"""
import csv
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"
WEB = ROOT / "docs"
TOOLS = ROOT / "tools"
PRIVATE_FIELDS = ("internal_note",)   # 內部維護紀錄，不輸出到公開網站


def read_csv(name):
    with (DATA / name).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def minutes(text):
    hour, minute = map(int, text.strip().split(":"))
    if hour < 0 or hour > 48 or minute < 0 or minute > 59 or (hour == 48 and minute):
        raise ValueError(text)
    return hour * 60 + minute


def number(value):
    """價格欄位：整數，空白或負數 → None（JSON null）"""
    try:
        n = int(str(value).strip())
        return n if n >= 0 else None
    except (ValueError, TypeError):
        return None


def main():
    restaurants = read_csv("restaurants.csv")
    hours = read_csv("hours.csv")

    lookup = {}
    for row in restaurants:
        rid = row["id"].strip()
        if not rid or rid in lookup:
            raise ValueError(f"Invalid or duplicate restaurant ID: {rid!r}")
        for field in PRIVATE_FIELDS:
            row.pop(field, None)
        row["verified"] = row.get("verified") == "1"
        row["review_required"] = row.get("review_required") == "1"
        row["price_min"] = number(row.get("price_min"))
        row["price_max"] = number(row.get("price_max"))
        row["price_level"] = number(row.get("price_level")) or 0
        row["hours"] = []
        lookup[rid] = row

    skipped = 0
    for slot in hours:
        rid = slot["restaurant_id"].strip()
        if rid not in lookup:
            raise ValueError(f"Unknown restaurant in hours.csv: {rid}")
        try:
            day = int(slot["weekday"])
            start, end = minutes(slot["open"]), minutes(slot["close"])
            if end < start:
                end += 1440
            if not (1 <= day <= 7) or start >= 1440 or end <= start or end > 2880:
                raise ValueError("range")
        except ValueError:
            skipped += 1
            print("Skipped invalid hours:", dict(slot))
            continue
        lookup[rid]["hours"].append({"day": day, "open": start, "close": end})

    for row in restaurants:
        row["hours"].sort(key=lambda s: (s["day"], s["open"]))

    payload = json.dumps(restaurants, ensure_ascii=False, indent=2)
    template = (TOOLS / "index_template.html").read_text(encoding="utf-8-sig")
    if "__RESTAURANT_DATA__" not in template:
        raise ValueError("Missing __RESTAURANT_DATA__ placeholder in tools/index_template.html")

    # 避免資料中的 < > & 破壞 <script>；\uXXXX 在 JavaScript 與 JSON 都合法
    safe = payload.replace("<", "\\u003c").replace(">", "\\u003e").replace("&", "\\u0026")

    WEB.mkdir(exist_ok=True)
    (WEB / "restaurants.json").write_text(payload, encoding="utf-8")
    (WEB / "index.html").write_text(template.replace("__RESTAURANT_DATA__", safe), encoding="utf-8")

    print("Website updated successfully.")
    print("Restaurants:", len(restaurants))
    print("Business hours:", len(hours) - skipped)


if __name__ == "__main__":
    main()
