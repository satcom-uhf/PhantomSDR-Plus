#!/bin/bash

# Work in the folder this script lives in (frequencylist/), wherever the
# station is installed and whoever calls it — cron included.
cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" || exit 1

# EiBi schedule for the SW Schedule window (frontend/public/eibi.json). Goes to
# the network at most once a day; a failure there never stops the markers.
bash ./update-eibi.sh || echo "EiBi update failed, SW Schedule keeps its last list"

# ── HFCC: is there a newer schedule? ─────────────────────────────────────────
# The current list (0.TXT) is replaced only by a complete new one: when the
# site does not answer, answers without the release line, or the download or
# unzip fails, the station keeps the list it has and tries again next run.
hfcc_keep() { echo "HFCC: $1 -- keeping the current list"; }
HFCC_URL="https://new.hfcc.org/data/"
if ! curl -sS -f -L -m 60 "$HFCC_URL" -o ./curl-output.txt.part; then
	rm -f ./curl-output.txt.part
	hfcc_keep "the site did not answer"
else
	mv -f ./curl-output.txt.part ./curl-output.txt
	# the last "Last updated on" line names the newest release's zip
	lastUpdateLine=$(grep "Last updated on " ./curl-output.txt | tail -1)
	echo "Last Update: $lastUpdateLine"
	currentUpdateLine=$(<./currentUpdateFile.txt) 2>/dev/null
	# compare without newlines, tabs, CRs and spaces
	lastCmp=$(echo $lastUpdateLine | tr -d '\n\t\r ')
	currentCmp=$(echo $currentUpdateLine | tr -d '\n\t\r ')
	zipPath=$(echo "$lastUpdateLine" | cut -d'"' -f 2)      # e.g. b26/b26allx2.zip
	zipArchive=$(basename "$zipPath")
	if [ -z "$lastCmp" ] || ! [[ "$zipArchive" =~ ^[A-Za-z][0-9][0-9]allx2\.zip$ ]]; then
		hfcc_keep "the page has no release line"
	elif [[ "$lastCmp" == "$currentCmp" ]] && [ -s ./0.TXT ]; then
		echo "match --> no download needed"
	else
		echo "new download needed"
		echo "old release: $currentUpdateLine"
		echo "new release: $lastUpdateLine"
		dbFilename=${zipArchive:0:3}
		dbFilename=${dbFilename^^}all00.TXT                   # e.g. B26all00.TXT
		tmp=$(mktemp -d ./.hfcc-new.XXXXXX)
		if curl -sS -f -L -m 300 "$HFCC_URL$zipPath" -o "$tmp/$zipArchive" \
		   && unzip -o -q "$tmp/$zipArchive" -d "$tmp" \
		   && [ -s "$tmp/$dbFilename" ]; then
			rm -f ./*0.TXT ./*.zip
			mv -f "$tmp/$zipArchive" ./
			mv -f "$tmp/$dbFilename" ./0.TXT
			# the tables that come with it (broadcas.txt, site.txt, ...)
			for f in "$tmp"/*; do [ -f "$f" ] && mv -f "$f" ./; done
			echo "$lastUpdateLine" > ./currentUpdateFile.txt
			echo "HFCC: $zipArchive installed"
		else
			hfcc_keep "the download of $zipArchive failed"
		fi
		rm -rf "$tmp"
	fi
fi

##############################################################
# Generate current shortwave stations
python3 generate-current-shortwave.py

##############################################################
# Combine marker files using Python
# Priority: mymarkers.json first, then decodermarkers.json, then
# shortwavestations.json. Duplicates removed by FREQUENCY ONLY (the earlier
# file's version kept). decodermarkers.json ships with PhantomSDR-Plus and is
# replaced by every update: put your own markers in mymarkers.json.

echo ""
echo "Combining marker files..."
echo "========================================" 

python3 << 'PYTHON_EOF'
import json
import sys
import os

# Initialize markers array
markers = []

# 1. Load mymarkers.json first (YOUR CUSTOM MARKERS - PRIORITY)
print("Loading mymarkers.json...")
my_markers = []
try:
    with open('mymarkers.json', 'r') as f:
        my_markers = json.load(f)
        print(f"  ✓ Loaded {len(my_markers)} custom markers")
except FileNotFoundError:
    print("  ⚠ File not found, skipping")
except json.JSONDecodeError as e:
    print(f"  ✗ JSON error: {e}")
    sys.exit(1)

# 1b. decodermarkers.json — the project's decoder markers (clicking one starts
#     its decoder). Skipped where mymarkers.json already has that frequency.
print("Loading decodermarkers.json...")
decoder_markers = []
try:
    with open('decodermarkers.json', 'r') as f:
        decoder_markers = json.load(f)
        print(f"  ✓ Loaded {len(decoder_markers)} decoder markers")
except FileNotFoundError:
    print("  ⚠ File not found, skipping")
except json.JSONDecodeError as e:
    print(f"  ✗ JSON error: {e}")
    sys.exit(1)
_mine = set(m['frequency'] for m in my_markers)
decoder_markers = [m for m in decoder_markers if m['frequency'] not in _mine]

# 2. Load shortwavestations.json (auto-generated)
print("Loading shortwavestations.json...")
shortwave_markers = []
try:
    with open('shortwavestations.json', 'r') as f:
        shortwave_markers = json.load(f)
        print(f"  ✓ Loaded {len(shortwave_markers)} shortwave markers")
except FileNotFoundError:
    print("  ⚠ File not found, skipping")
except json.JSONDecodeError as e:
    print(f"  ✗ JSON error: {e}")
    sys.exit(1)

# 3. Remove duplicates - keep mymarkers.json version
# IMPORTANT: Check by FREQUENCY ONLY (not frequency + name)
print("\nRemoving duplicates by frequency (keeping your custom markers)...")

# Frequencies already taken by your markers or the decoder markers
my_frequencies = set(m['frequency'] for m in my_markers) | set(m['frequency'] for m in decoder_markers)

# Filter shortwave markers - remove any with same frequency as mymarkers
filtered_shortwave = []
duplicates_removed = 0
removed_details = []

for sw in shortwave_markers:
    if sw['frequency'] not in my_frequencies:
        filtered_shortwave.append(sw)
    else:
        duplicates_removed += 1
        # Find the corresponding mymarker
        my_marker = next((m for m in my_markers + decoder_markers if m['frequency'] == sw['frequency']), None)
        if my_marker:
            removed_details.append({
                'frequency': sw['frequency'],
                'removed': sw['name'],
                'kept': my_marker['name']
            })

if duplicates_removed > 0:
    print(f"  ✓ Removed {duplicates_removed} duplicate(s) from shortwave")
    print(f"  ✓ Kept {len(filtered_shortwave)} unique shortwave markers")
    
    # Show details of removed duplicates
    if removed_details:
        print(f"\n  Duplicates removed (same frequency):")
        for dup in removed_details[:5]:  # Show first 5
            freq_mhz = dup['frequency'] / 1e6
            print(f"    {freq_mhz:>7.3f} MHz: Removed '{dup['removed']}', kept '{dup['kept']}'")
        if len(removed_details) > 5:
            print(f"    ... and {len(removed_details) - 5} more")
else:
    print(f"  ✓ No duplicates found")

# The HFCC broadcasters carry "source": "hfcc", so the page can hide them
# (the EiBi window's "Hide HFCC markers") without hiding your own markers or
# the decoder markers.
for sw in filtered_shortwave:
    sw["source"] = "hfcc"

# 4. Combine: YOUR MARKERS FIRST, then filtered shortwave
markers.extend(my_markers)
markers.extend(decoder_markers)
markers.extend(filtered_shortwave)

# 5. eliminate blacklisted markers
# One station name per line in blacklist.txt (case-insensitive). A marker name
# can hold several stations, one per line ("A\nB"). Each station whose name
# contains a blacklisted name is taken out; the marker stays with the stations
# that are left, and is dropped only when none are left.
# DRM markers (mode "DRM") are never blacklisted.
print("looking for blacklisted markers ...")
blacklist = []
if os.path.exists('blacklist.txt'):
    with open('blacklist.txt', 'r', encoding='utf-8') as file:
        blacklist = [l.strip().lower() for l in file if l.strip()]
else:
    print("  no blacklist.txt, skipping")

def is_blacklisted_station(station):
    station = station.lower()
    return any(b in station for b in blacklist)

kept = []
removed_count = 0
trimmed_count = 0
for m in markers:
    if not blacklist or str(m.get("mode", "")).upper() == "DRM":
        kept.append(m)
        continue
    stations = m.get("name", "").split("\n")
    left = [st for st in stations if not is_blacklisted_station(st)]
    if len(left) == len(stations):
        kept.append(m)
    elif left:
        print("\t" + " / ".join(stations) + "  -->  " + " / ".join(left))
        m["name"] = "\n".join(left)
        kept.append(m)
        trimmed_count += 1
    else:
        print("\t" + " / ".join(stations) + "  is blacklisted")
        removed_count += 1
markers = kept
print(f"  removed {removed_count} blacklisted markers, trimmed {trimmed_count} shared ones")

# 6. Create final structure
output = {
    "markers": markers
}



# Write to markers.json in parent directory
try:
    with open('../markers.json', 'w') as f:
        json.dump(output, f, indent=2)
    
    print("")
    print("========================================")
    print(f"✓ Created markers.json successfully!")
    print(f"  Your custom markers: {len(my_markers)} (first)")
    print(f"  Decoder markers:     {len(decoder_markers)} (not already yours)")
    print(f"  Shortwave markers:   {len(filtered_shortwave)} (after)")
    print(f"  Total markers:       {len(markers)}")
    print("========================================")
    
except Exception as e:
    print(f"✗ Error writing markers.json: {e}")
    sys.exit(1)

PYTHON_EOF

# Check if Python script succeeded
if [ $? -eq 0 ]; then
    echo ""
    echo "Done! markers.json has been updated."
else
    echo ""
    echo "ERROR: Failed to create markers.json"
    exit 1
fi
