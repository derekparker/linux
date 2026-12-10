#!/bin/sh
# Send the v2 series. Dry run unless called with --send.
# Run from your kernel checkout so its sendemail config applies.
set -e
dir=$(dirname "$0")
mode=--dry-run
[ "$1" = "--send" ] && mode=

git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=bpf@vger.kernel.org \
	--cc=ast@kernel.org --cc=daniel@iogearbox.net --cc=andrii@kernel.org \
	--cc=eddyz87@gmail.com --cc=memxor@gmail.com --cc=song@kernel.org \
	--cc=jolsa@kernel.org --cc=oleg@redhat.com \
	"$dir"/v2-000*.patch
