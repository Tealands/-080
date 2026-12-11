#include<stdio.h>
#include<time.h> // time() 関数を利用するために必要
#define M (5)

void init_genrand64(unsigned long long seed); // initialzes mt
long long genrand64_int63(void); // generates a random number on [0, 2^63-1]-interval
double genrand64_real1(void); // generates a random number on [0,1]-real-interval

int mySlotMachine( int id, double *p ){
	/* この部分を作成する */
	return 0;
}

int main ( void ){
	int id;
	int reward;
	double p[M+1]={ -1, 0.3, 0.1, 0.9, 0.7, 0.5 }; // 確率は固定．p[0] は欠番
	
	init_genrand64(time(NULL)); // 疑似乱数の初期化を現在時間を用いて行う
	
	id = 3; // 3 番目のスロットマシンを指定する．
	reward = mySlotMachine( id, p ); // スロットマシン 3 を 1 度だけ試行して得た報酬を reward に代入
	printf("%d %d\n", id, reward); // 得た報酬を出力する．
	
	id = 5; // 5 番目のスロットマシンを指定する．
	reward = mySlotMachine( id, p ); // スロットマシン 3 を 1 度だけ試行して得た報酬を reward に代入
	printf("%d %d\n", id, reward); // 得た報酬を出力する．
	
	return 0;
}