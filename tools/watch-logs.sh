#!/usr/bin/env bash
# Dev tool: follows TurfWar.log and ViceHook.log of the VODKA mods folder; prefixes each line, flags problems.
M=/d/Downloads/GTAVI/vodka-win64/mods
tail -n 0 -F "$M/TurfWar.log" "$M/ViceHook.log" 2>/dev/null | while IFS= read -r line; do
  case "$line" in
    "==> "*) src=${line#==> }; src=${src%% <==}; src=${src##*/}; continue ;;
    "") continue ;;
  esac
  flag=""
  echo "$line" | grep -qiE "refused|fail|error|crash|exception|not spawned|lost|down \(" && flag="!! "
  echo "${flag}[${src:-log}] $line"
done
