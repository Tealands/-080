#include<stdio.h>
#include<time.h>

/* Mersenne Twister */
void init_genrand64(unsigned long long seed); // initialzes mt
long long genrand64_int63(void); // generates a random number on [0, 2^63-1]-interval
double genrand64_real1(void); // generates a random number on [0,1]-real-interval

int main ( void ){
	int i, m, slotmachine;
	double rnd;
	unsigned long long seed;
	
	seed = (unsigned long long)time(NULL);
	init_genrand64( seed );
	
	m = 5;
	
	for( i = 0; i < 10; i++ ){
		slotmachine = genrand64_int63() % m;
		rnd = genrand64_real1();
		printf( "%d\t%lf\n", slotmachine, rnd );
	}
	
	return 0;
}
