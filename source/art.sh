set -eu
node art.js
for i in card digits strip icon mark; do
  inkscape "$i.svg" -o "$i.png" >/dev/null
  convert "$i.png" -depth 8 BGRA:"$i.raw"
done
