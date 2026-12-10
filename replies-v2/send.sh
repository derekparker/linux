#!/bin/sh
# Send the two replies to the v2 Sashiko reviews. Dry run unless called
# with --send. Run from your kernel checkout so its sendemail config applies.
set -e
dir=$(dirname "$0")
mode=--dry-run
[ "$1" = "--send" ] && mode=

git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=sashiko-reviews@lists.linux.dev --to=bpf@vger.kernel.org \
	--in-reply-to='<sashiko-outbox-262181@kernel.org>' \
	"$dir/1-sashiko-patch1.txt"

git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=sashiko-reviews@lists.linux.dev --to=bpf@vger.kernel.org \
	--in-reply-to='<sashiko-outbox-262172@kernel.org>' \
	"$dir/2-sashiko-patch2.txt"
