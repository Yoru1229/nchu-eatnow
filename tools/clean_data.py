#!/usr/bin/env python3
"""
NCHU Eat-Now 2.1 資料整理腳本（可重複執行）

做的事：
  1. 公開備註 (note / note_en) 與內部紀錄 (internal_note) 分開
  2. 修正「分類與備註矛盾」（例如火鍋店備註寫「歸入麵食小吃」）
  3. 新增「興大校內」區域（地址為興大路145號且標示校內／圓廳／男宿等者）
  4. 標記需要重新核對的店家 (review_required)
  5. 產生 reports/data_audit.csv、reports/verification_todo.csv，
     並把修改紀錄追加到 reports/changes.csv

不會做的事：
  - 不會自行填寫 last_verified（沒有真的核對過就不能填日期）
  - 不會刪除或更改電話、地址、營業時間

用法：在專案根目錄執行  py tools/clean_data.py
"""
import csv
import re
import urllib.parse
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CSV_PATH = ROOT / "data" / "restaurants.csv"
REPORTS = ROOT / "reports"

# ---- 1. 需要改寫的中文公開備註（原文會保留在 internal_note）----
REWRITE_ZH = {
    "R014": "現榨果汁與烤吐司",
    "R016": "提供滷味與鹽酥雞",
    "R017": "提供魷魚羹及飯麵類餐點",
    "R018": "古早味紅茶與鮮榨果汁",
    "R019": "當歸鴨麵線與米血；週三常公休",
    "R020": "牛丼與日式咖哩；機器點餐",
    "R021": "日式咖哩與起司豬排咖哩飯",
    "R023": "素食蛋餅及香椿水煎包",
    "R030": "個人小火鍋",
    "R034": "日式炸牛排定食",
    "R035": "早午餐與咖啡簡餐",
    "R050": "麻辣火鍋，適合多人聚餐",
    "R083": "火鍋聚餐；營業至凌晨2點",
    "R084": "平價石頭火鍋",
}

# ---- 英文公開備註 ----
NOTE_EN = {
    "R014": "Fresh fruit juice and toasted sandwiches.",
    "R016": "Taiwanese braised snacks and fried chicken.",
    "R017": "Squid soup with rice and noodle options.",
    "R018": "Traditional Taiwanese black tea and fresh juice.",
    "R019": "Herbal duck vermicelli and rice blood cake.",
    "R020": "Japanese beef rice bowls and curry.",
    "R021": "Japanese curry and cheese pork cutlet curry.",
    "R022": "Vegetarian radish cakes. Evening hours may vary.",
    "R023": "Vegetarian egg pancakes and pan-fried buns.",
    "R030": "Individual Taiwanese hot pots.",
    "R034": "Japanese-style fried beef cutlet set meals.",
    "R035": "Brunch, coffee and light meals.",
    "R050": "Spicy hot pot for group dining.",
    "R069": "Taiwanese hot pots and seafood tofu pots.",
    "R083": "Hot pot for groups. Open until 2 AM.",
    "R084": "Affordable stone hot pot.",
    "R108": "Fresh milk tea and bubble milk tea near the basketball courts.",
    "R129": "Fried rice, noodles and braised pork rice, with late-night hours.",
    "R130": "Nantou-style noodles, minced pork rice and braised side dishes.",
    "R137": "Home-style lunch boxes and rice meals.",
    "R142": "Affordable lunch boxes. May close early when sold out.",
    "R149": "Sushi, Japanese rice bowls and hand rolls.",
}

# ---- 3. 區域修正 ----
CAMPUS_AREA = ("興大校內", "NCHU Campus")
CAMPUS_HINTS = ("校內", "圓廳", "維澈樓", "男宿", "學生活動中心", "西大門", "籃球場")
AREA_FIX_EXTRA = {
    # 忠孝路135號與135-1號相鄰，統一為忠孝路夜市
    "R021": ("忠孝路夜市", "Zhongxiao Night Market"),
}

# ---- 4. 備註中的內部管理用語 ----
INTERNAL_PATTERNS = [
    r"（[^）]*自動補齊[^）]*）",
    r"（[^）]*測試店家[^）]*）",
    r"[^；]*測試店家[^；]*；?",
    r"（?類型依下拉選單[^）；]*）?",
    r"（類型歸入[^）]*）",
]
REVIEW_KEYWORDS = ("測試店家", "自動補齊", "待確認", "推測", "建議核對", "不一致")
INTERNAL_KEYWORDS = ("測試店家", "自動補齊", "下拉選單", "分級3")


def read_rows():
    with CSV_PATH.open(encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        return reader.fieldnames, list(reader)


def write_rows(fields, rows):
    with CSV_PATH.open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields, lineterminator="\r\n")
        w.writeheader()
        w.writerows(rows)


def strip_internal(note):
    out = note
    for p in INTERNAL_PATTERNS:
        out = re.sub(p, "", out)
    return out.strip("；; ")


def maps_link(query):
    return "https://www.google.com/maps/search/?api=1&query=" + urllib.parse.quote(query)


def main():
    fields, rows = read_rows()
    for col in ("review_required",):
        if col not in fields:
            fields.append(col)

    changes = []

    def changed(rid, field, old, new):
        if old != new:
            changes.append({"id": rid, "field": field, "old": old, "new": new})

    # 重複電話
    phones = defaultdict(list)
    for r in rows:
        if r["phone"].strip():
            phones[r["phone"].strip()].append(r["id"])
    dup_phone_ids = {i for ids in phones.values() if len(ids) > 1 for i in ids}

    for r in rows:
        rid = r["id"]
        r.setdefault("review_required", "")
        original = r["note"]
        hist = r["internal_note"]

        # 1. 公開備註
        if rid in REWRITE_ZH:
            new_note = REWRITE_ZH[rid]
        else:
            new_note = strip_internal(original)
        if new_note != original:
            keep = "原始備註：" + original
            r["internal_note"] = (hist + " | " + keep) if hist else keep
            changed(rid, "note", original, new_note)
            r["note"] = new_note
        if rid in NOTE_EN and r["note_en"] != NOTE_EN[rid]:
            changed(rid, "note_en", r["note_en"], NOTE_EN[rid])
            r["note_en"] = NOTE_EN[rid]

        # 3. 區域
        if rid in AREA_FIX_EXTRA:
            zh, en = AREA_FIX_EXTRA[rid]
        elif "興大路145號" in r["address"] and any(h in r["address"] + original for h in CAMPUS_HINTS):
            zh, en = CAMPUS_AREA
        else:
            zh, en = r["area"], r["area_en"]
        if zh != r["area"]:
            changed(rid, "area", r["area"], zh)
            r["area"] = zh
        if en != r["area_en"]:
            changed(rid, "area_en", r["area_en"], en)
            r["area_en"] = en

        # 4. 需要核對
        flag = r["review_required"] == "1"
        scan = original + " " + r["internal_note"]
        if any(k in scan for k in REVIEW_KEYWORDS):
            flag = True
        if rid in dup_phone_ids:
            flag = True
        if r["verified"] == "1" and not r["source"].strip() and not r["verification_method"].strip():
            flag = True
        r["review_required"] = "1" if flag else "0"

    write_rows(fields, rows)

    # ---- 報告 ----
    REPORTS.mkdir(exist_ok=True)
    audit = []
    seen_addr = defaultdict(list)
    for r in rows:
        rid = r["id"]
        if r["verified"] != "1":
            audit.append((rid, "Unverified restaurant", r["name"]))
        else:
            if not r["last_verified"].strip():
                audit.append((rid, "Verified but missing last_verified date", r["name"]))
            if not r["source"].strip() and not r["verification_method"].strip():
                audit.append((rid, "Verified without evidence", r["name"]))
        if not r["source"].strip():
            audit.append((rid, "Missing source", r["name"]))
        if not r["address"].strip():
            audit.append((rid, "Missing address", r["name"]))
        if r["internal_note"].strip() and r["review_required"] == "1":
            audit.append((rid, "Manual review required", r["internal_note"]))
        elif r["review_required"] == "1" and rid not in dup_phone_ids:
            audit.append((rid, "Manual review required", r["note"]))
        if r["address"].strip():
            seen_addr[r["address"].strip()].append(rid)
    for phone, ids in phones.items():
        if len(ids) > 1:
            for i in ids:
                audit.append((i, "Duplicate phone", phone))
    for addr, ids in seen_addr.items():
        if len(ids) > 1:
            for i in ids:
                audit.append((i, "Duplicate address", addr))
    audit.sort()
    with (REPORTS / "data_audit.csv").open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f, lineterminator="\r\n")
        w.writerow(["id", "issue", "detail"])
        w.writerows(audit)

    # 優先核對清單（Google Maps 搜尋入口，僅供查證用，不代表已查證）
    priority = []
    by_id = {r["id"]: r for r in rows}
    for phone, ids in phones.items():
        if len(ids) > 1:
            for i in ids:
                r = by_id[i]
                priority.append((i, r["name"], "Duplicate phone " + phone, r["address"]))
    for r in rows:
        if r["verified"] == "1" and not r["source"].strip() and not r["verification_method"].strip():
            priority.append((r["id"], r["name"], "Verified without source", r["address"]))
    with (REPORTS / "verification_todo.csv").open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f, lineterminator="\r\n")
        w.writerow(["id", "name", "reason", "address", "google_maps_search", "verification_method", "last_verified"])
        for i, name, reason, addr in sorted(priority):
            w.writerow([i, name, reason, addr, maps_link(name + " " + addr), "", ""])

    # 修改紀錄：追加（避免重複追加同樣的內容）
    path = REPORTS / "changes.csv"
    with path.open(encoding="utf-8-sig", newline="") as f:
        old_changes = list(csv.DictReader(f))
    known = {(c["id"], c["field"], c["old"], c["new"]) for c in old_changes}
    for c in changes:
        if (c["id"], c["field"], c["old"], c["new"]) not in known:
            old_changes.append(c)
    with path.open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["id", "field", "old", "new"], lineterminator="\r\n")
        w.writeheader()
        w.writerows(old_changes)

    print("Restaurants:", len(rows))
    print("Changes this run:", len(changes))
    print("Review required:", sum(1 for r in rows if r["review_required"] == "1"))
    print("Priority verification items:", len(priority))


if __name__ == "__main__":
    main()
