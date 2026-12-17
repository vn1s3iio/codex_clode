#!/usr/bin/env bash
# Run with Git Bash. Only read the source. Build snapshots with a private index.
set -euo pipefail
if [[ "$0" == */* ]]; then cd "${0%/*}"; fi
cd ..
src=/d/xiaobaiFOC
project=xiaobaiFOC
mode=${1:-preview}
if [[ "$mode" == scheduled ]]; then
  export PATH="/mingw64/bin:/usr/bin:$PATH" GIT_TERMINAL_PROMPT=0 GCM_INTERACTIVE=never
  exec >.git/xiaobai-sync.log 2>&1
  date
  mode=publish
  git rev-parse --verify -q refs/xiaobai/last >/dev/null || { echo "Run upload first"; exit 1; }
fi
ref=refs/xiaobai/last
stop(){ echo "$*" >&2; exit 1; }
case "$mode" in preview|upload|publish|watch) ;; *) stop 'Use preview, upload, publish or watch';; esac
[[ -d "$src/keil_project" && -d "$src/svpwm_explain" ]] || stop 'Check D:/xiaobaiFOC'
[[ $(git branch --show-current) == main ]] || stop 'Switch to main'
tmp=$(mktemp -d)
trap 'rm -f "$tmp/index" "$tmp/changes" "$tmp/files"; rmdir "$tmp"' EXIT
export GIT_INDEX_FILE="$tmp/index"
if command -v cygpath >/dev/null; then GIT_INDEX_FILE=$(cygpath -m "$tmp/index"); fi
export GIT_PAGER=cat
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=core.quotePath GIT_CONFIG_VALUE_0=false
sync_once(){
  git fetch -q origin refs/heads/main:refs/remotes/origin/main
  base=$(git rev-parse origin/main)
  git merge-base --is-ancestor HEAD "$base" || stop 'Local commits pending'
  old=$(git rev-parse --verify -q "$base:$project" || true)
  last=$(git rev-parse --verify -q "$ref" || true)
  [[ "$old" == "$last" ]] || stop 'Remote project changed. Compare before syncing.'
  [[ "$mode" != watch || -n "$last" ]] || stop 'Run upload first'
  git read-tree --empty
  git --work-tree="$src" -c core.autocrlf=false add -A -- . \
    ':(exclude,icase)**/Objects/**' ':(exclude,icase)**/Listings/**' \
    ':(exclude,icase)**/*.uvguix.*' ':(exclude,icase)**/*.build_log.htm'
  tree=$(git write-tree)
  git ls-tree -rl "$tree" > "$tmp/files"
  [[ -s "$tmp/files" ]] || stop 'Empty snapshot'
  awk '$1!="100644" && $1!="100755" || $4>=104857600 {print; bad=1} END{exit bad}' "$tmp/files" || stop 'Check large files, links or nested repos'
  if git ls-files | grep -Ei '(^|/)(\.env(\..*)?|id_rsa|id_ed25519|credentials|.*\.(pem|key|p12|pfx))$'; then stop 'Sensitive filename'; fi
  if git grep --cached -IlE -e 'BEGIN ([A-Z0-9 ]+ )?PRIVATE KEY|gh[pors]_[a-zA-Z0-9]{30}|github_pat_[a-zA-Z0-9_]{30}'; then stop 'Possible credential'; else [[ $? == 1 ]] || stop 'Scan failed'; fi
  [[ "$old" != "$tree" ]] || { echo 'No changes'; return 0; }
  git read-tree "$base"
  if [[ -n "$old" ]]; then git ls-files -z -- "$project/" | git update-index --force-remove -z --stdin; fi
  git read-tree --prefix="$project/" "$tree"
  git diff --cached --no-renames --name-status "$base" > "$tmp/changes"
  cat "$tmp/changes"
  git diff --cached --shortstat "$base"
  [[ "$mode" != preview ]] || return 0
  if [[ "$mode" == upload ]]; then
    read -r -p 'Review files and permissions. Type PUSH to publish: ' answer
    [[ "$answer" == PUSH ]] || stop 'Cancelled'
  fi
  commit=$(git -c user.name=vn1s3iio -c user.email=vn1s3iio@users.noreply.github.com commit-tree "$(git write-tree)" -p "$base" -m "Sync xiaobaiFOC")
  git push origin "$commit:refs/heads/main"
  git update-ref "$ref" "$tree"
  echo "Uploaded $commit"
}
sync_once
if [[ "$mode" == watch ]]; then
  while sleep 300; do sync_once; done
fi
