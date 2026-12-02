#!/bin/bash
# usage: match.sh <games per colour>
# plays computer5 vs computer4 from both sides and counts results
N=${1:-10}
cd ~/cscb07-chess
w5=0; w4=0; draw=0; unfinished=0

play() {   # $1 = white player, $2 = black player
    (echo "game $1 $2"; for i in $(seq 400); do echo move; done) | ./chess | grep -E "Checkmate|Stalemate"
}

for i in $(seq $N); do
    r=$(play computer5 computer4)            # Level 5 is White
    case "$r" in
        *"White wins"*) w5=$((w5+1)) ;;
        *"Black wins"*) w4=$((w4+1)) ;;
        *Stalemate*)    draw=$((draw+1)) ;;
        *)              unfinished=$((unfinished+1)) ;;
    esac

    r=$(play computer4 computer5)            # Level 5 is Black
    case "$r" in
        *"Black wins"*) w5=$((w5+1)) ;;
        *"White wins"*) w4=$((w4+1)) ;;
        *Stalemate*)    draw=$((draw+1)) ;;
        *)              unfinished=$((unfinished+1)) ;;
    esac
    echo "after $((2*i)) games:  L5 $w5   L4 $w4   draw $draw   unfinished $unfinished"
done