#!/bin/sh
# Send the three review replies. Dry run unless called with --send.
# Run from your kernel checkout so its sendemail config applies.
set -e
dir=$(dirname "$0")
mode=--dry-run
[ "$1" = "--send" ] && mode=

orig_cc="--cc=ast@kernel.org --cc=daniel@iogearbox.net --cc=andrii@kernel.org
 --cc=eddyz87@gmail.com --cc=memxor@gmail.com --cc=song@kernel.org
 --cc=jolsa@kernel.org --cc=oleg@redhat.com"

# bpf-ci bot, patch 1: reply to all of its recipients.
git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=bot+bpf-ci@kernel.org --to=bpf@vger.kernel.org $orig_cc \
	--cc=martin.lau@kernel.org --cc=yonghong.song@linux.dev \
	--cc=mason@kernel.org --cc=ihor.solodrai@linux.dev \
	--in-reply-to='<45db8aea6a5cb47e13a4c0403425de43c68b1c3b700d722ee6412e1405357a38@mail.kernel.org>' \
	"$dir/1-bpf-ci-arm64.txt"

# Sashiko, patch 1: Cc the maintainers, since it raises the MIPS/C-SKY question.
git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=sashiko-reviews@lists.linux.dev --to=bpf@vger.kernel.org $orig_cc \
	--in-reply-to='<sashiko-outbox-259392@kernel.org>' \
	"$dir/2-sashiko-patch1.txt"

# Sashiko, patch 2.
git send-email $mode --confirm=never --suppress-cc=all \
	--from="Derek Parker <deparker@redhat.com>" \
	--to=sashiko-reviews@lists.linux.dev --to=bpf@vger.kernel.org \
	--in-reply-to='<sashiko-outbox-259384@kernel.org>' \
	"$dir/3-sashiko-patch2.txt"
