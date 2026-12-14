#!/bin/sh
# fetch_stories.sh DIR - download the free test stories into DIR and
# check their MD5s (tests/stories.txt).  Never commit the stories.
set -eu
OZMOO=42565111ace25cc3e45da68d0a65f9ad0266d2a1
here=$(cd "$(dirname "$0")" && pwd)
dir=$1
mkdir -p "$dir"
grep -v '^#' "$here/stories.txt" | while read -r name md5 path; do
	[ -n "$name" ] || continue
	if [ ! -f "$dir/$name" ]; then
		curl -fsSL -o "$dir/$name" \
		    "https://raw.githubusercontent.com/johanberntsson/ozmoo/$OZMOO/$path"
	fi
	got=$( (md5sum "$dir/$name" 2>/dev/null || md5 -r "$dir/$name") | cut -d' ' -f1)
	if [ "$got" != "$md5" ]; then
		echo "fetch_stories: $name md5 $got, want $md5" >&2
		exit 1
	fi
done
echo "stories ready in $dir"
