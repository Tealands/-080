set term postscript eps enhanced color

set output "figure_name.eps"      # 出力する図のファイル名を指定．
                                  # figure_name.eps の部分を適宜変更してください．

set tics font ",18"               # メモリの数字の文字サイズを 18 に設定．
                                  # メモリが見辛いと感じたら 18 の部分の数値を適宜変更してください．

set xlabel "Play n" font ",22"            # x軸のラベルを指定．
set ylabel "Averaged Reward" font ",22"   # y軸のラベルを指定．
                                          # font ",22" の部分でラベルの文字サイズを22に設定している．
                                          # ラベルが見辛いと感じたら 22 の部分の数値を適宜変更してください．
                                          # x軸とy軸のラベルは適宜変更してください．

set key font ",18"         # 凡例の文字サイズを 18 に設定．

set xrange [0:500]         # x軸の値の範囲を設定．
                           # この例では，x軸の下限値は 0，上限値は 500 に設定されている．
set yrange [0:1]           # y軸の値の範囲を設定．
                           # この例の場合，y軸の下限値は 0 ，上限値は 1 に設定されている．
                           # x軸とy軸の下限値と上限値は適宜変更してください．

plot "datafile1.txt" with linespoint pointsize 0.8 linewidth 2 title "Greedy ({/Symbol e} = 1", \
     "datafile2.txt" with linespoint pointsize 0.8 linewidth 2 title "Softmax ({/Symbol t} = 1)", \
     "datafile3.txt" with linespoint pointsize 0.8 linewidth 2 title "Softmax ({/Symbol a} = 1)"

# datafile1.txt，datafile2.txt，datafile3.txt はグラフの描画に使うデータファイル名．適宜変更してください．
# pointsize の後ろの数値(この例では1.5の部分)を変更すると，点の大きさを変えることができる．
# linewidth の後ろの数値(この例では2の部分)を変更すると，線の太さを変えることができる．
# title の後ろに文字列を書くことで凡例を入れることができる．
# title "xxxx" の xxxx の部分に対応する記号の意味を表す適切な単語を記入しましょう．
