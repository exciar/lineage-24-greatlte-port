snap(){ cat /proc/[0-9]*/stat 2>/dev/null | sed -E 's/^([0-9]+) \((.*)\) /\1 \2\t/' | awk -F'\t' '{split($1,a," "); n=$1; sub(/^[0-9]+ /,"",n); gsub(/ /,"_",n); split($2,b," "); print a[1], b[12]+b[13], n}'; }
uptime; dumpsys display | grep -m1 mScreenState; grep -E "^(cpu|ctxt|intr|softirq)" /proc/stat | cut -c1-90 > /data/local/tmp/i1; cat /proc/interrupts > /data/local/tmp/q1; snap > /data/local/tmp/s1; sleep 10; snap > /data/local/tmp/s2; cat /proc/interrupts > /data/local/tmp/q2; grep -E "^(cpu|ctxt|intr|softirq)" /proc/stat | cut -c1-90 > /data/local/tmp/i2
paste -d'|' /data/local/tmp/i1 /data/local/tmp/i2 | head -1
awk 'NR==FNR{a[$1]=$2;next}{d=$2-a[$1]; if(($1 in a)&&d>4) print d/10 "% " $1" "$3" "$4}' /data/local/tmp/s1 /data/local/tmp/s2 | sort -rn | head -22
echo "== interrupts per second"; awk 'NR==FNR{t=0;for(i=2;i<=9;i++)t+=$i;a[$1]=t;next}{t=0;for(i=2;i<=9;i++)t+=$i;d=(t-a[$1])/10;if(d>40)print d,$1,$(NF-1),$NF}' /data/local/tmp/q1 /data/local/tmp/q2 | sort -rn | head -10
rm /data/local/tmp/i1 /data/local/tmp/i2 /data/local/tmp/q1 /data/local/tmp/q2 /data/local/tmp/s1 /data/local/tmp/s2
ps -AT -o PID,TID,S,CMD,WCHAN 2>/dev/null | awk '$3=="D"||$3=="R"' | head
