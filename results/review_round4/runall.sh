cd /home/claude/y2; mkdir -p out
job(){ [ -s out/$1_$2_$3.csv ] || { ./cmcodec $1 $2 $3 3 > out/tmp_$1_$2_$3 2>> log.txt && mv out/tmp_$1_$2_$3 out/$1_$2_$3.csv; }; }
export -f job
( cd /home/claude/y1; grep -q coded s4.txt || ./semcm_m 4 bits_k4.csv > s4.txt 2> e4.txt; grep -q coded s8.txt || ./semcm_m 8 bits_k8.csv > s8.txt 2> e8.txt ) &
for K in 4 8; do for m in 0 1 2; do for s in 0 1 2 3 4 5 6 7 8 9; do echo $K $m $s; done; done; done | xargs -P1 -L1 bash -c 'job $0 $1 $2'
wait
