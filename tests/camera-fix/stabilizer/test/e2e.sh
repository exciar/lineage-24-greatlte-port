cd "$1"; rm -rf /tmp/e; mkdir -p /tmp/e; cp -r *.cpp *.h old /tmp/e; P="$PWD/../shots/v.nv21"; O="$PWD"; cd /tmp/e; g++ -O3 -march=native -Wall -Wno-unused -Wno-unused-result -o k e2e.cpp VideoStabilizer.cpp || exit 1
for s in 0 1; do for p in 0 120 240 360; do ./k "$P" $p 122 $s > "$O/e$s.$p.txt" & done; done; wait; wc -l "$O"/e?.*.txt | tail -1
