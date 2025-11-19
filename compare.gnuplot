set terminal pngcairo size 800,600
set output "compare.png"
set title "Transport Equation: Explicit vs Implicit vs Analytic"
set xlabel "x"
set ylabel "u(x,T)"
plot "exact.dat" with lines lw 3 lc rgb "black" title "Analytic", \
     "explicit.dat" with lines lw 2 lc rgb "red" title "Explicit", \
     "implicit.dat" with lines lw 2 lc rgb "blue" title "Implicit"