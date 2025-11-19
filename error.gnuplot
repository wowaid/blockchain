set terminal pngcairo size 1000,600
set output "error.png"
set title "Error vs Time"
set xlabel "time"
set ylabel "Error"
set grid
set key outside

plot "error.dat" using 1:2 with lines lw 2 lc rgb "red" title "Explicit L2", \
     "error.dat" using 1:3 with lines lw 2 lc rgb "dark-red" title "Explicit Max", \
     "error.dat" using 1:4 with lines lw 2 lc rgb "blue" title "Implicit L2", \
     "error.dat" using 1:5 with lines lw 2 lc rgb "dark-blue" title "Implicit Max"
