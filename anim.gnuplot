set terminal gif animate delay 10 size 1000,600
set output "wave.gif"
set title "1D Convection Equation Wave Propagation"
set xlabel "x"
set ylabel "U(x,t)"
set grid
set yrange [-1:1]

do for [i=0:1000] {
    plot "exact.dat" index i using 2:3 with lines lw 3 lc rgb "black" title "Analytic", \
         "explicit.dat" index i using 2:3 with lines lw 2 lc rgb "red" title "Explicit", \
         "implicit.dat" index i using 2:3 with lines lw 2 lc rgb "blue" title "Implicit"
}
