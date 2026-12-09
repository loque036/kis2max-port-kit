#!/bin/bash
# Apply device/zte/v815w/patches/<project path>/*.patch to the source tree, in order.
# Run from the top of the Android tree after every `repo sync`.
#
# Each patch becomes a local commit whose message ends with "kis2max-patch: <project>/<file>", so a
# second run skips what is already there (repo sync drops these commits again).
set -e -o pipefail
P=device/zte/v815w/patches
export GIT_AUTHOR_NAME="${GIT_AUTHOR_NAME:-kis2max patches}" GIT_AUTHOR_EMAIL="${GIT_AUTHOR_EMAIL:-kis2max@localhost}"
export GIT_COMMITTER_NAME="$GIT_AUTHOR_NAME" GIT_COMMITTER_EMAIL="$GIT_AUTHOR_EMAIL"
for dir in $(cd "$P" && find . -name '*.patch' -printf '%h\n' | sort -u); do
  proj=${dir#./}
  for p in "$P/$proj"/*.patch; do
    name=$(basename "$p")
    tag="kis2max-patch: $proj/$name"
    if [ -n "$(git -C "$proj" log -n 100 -F --grep="$tag" --format=%h)" ]; then
      echo "already applied: $proj $name"
      continue
    fi
    subject=$(sed -n 's/^Subject: \(\[PATCH[^]]*\] \)\{0,1\}//p' "$p" | head -1)
    [ -n "$subject" ] || subject="${name%.patch}"
    git -C "$proj" apply --index --whitespace=nowarn "$PWD/$p"
    git -C "$proj" commit -q --no-verify -m "$subject" -m "$tag"
    echo "applied: $proj $name"
  done
done
