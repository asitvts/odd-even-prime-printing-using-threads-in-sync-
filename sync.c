#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>






// gracefully handle ctrl+c
void sig(int signum){
	if(signum==SIGINT){
		printf("\nterminating\n");
		exit(0);
	}
}


int primes[101];

void fillPrimes(){

	memset(primes,0,sizeof(primes));
	
	for(int i=2; i<=100; i++){
		int is=1;
		for(int j=2; j*j<=i; j++){
			if(i%j==0){
				is=0;
				break;
			}
		}
		if(is)primes[i]=1;
	}
	
}



typedef struct Syncer{

	int turn;
	int prime_done;


	pthread_mutex_t mutex;
	pthread_cond_t cond;
	
	
}Syncer;


void init(Syncer* s){

	s->turn=1;
	s->prime_done=0;
	
	pthread_mutex_init(&s->mutex,NULL);
	pthread_cond_init(&s->cond,NULL);
}

void destroy(Syncer* s){

	pthread_mutex_destroy(&s->mutex);
	pthread_cond_destroy(&s->cond);

}



void lock(Syncer* s, int caller){

	pthread_mutex_lock(&s->mutex);
	
	while(s->turn!=caller){
		pthread_cond_wait(&s->cond,&s->mutex);
	}
	
	//pthread_mutex_unlock(&s->mutex);

}

void unlock(Syncer* s, int caller){

	//pthread_mutex_lock(&s->mutex);
	
	if(s->turn == 1)s->turn =2;
	else if(s->turn == 2){
		if(s->prime_done)s->turn=1;
		else s->turn = 3;
	}
	else s->turn = 1;
	
	
	pthread_cond_broadcast(&s->cond);
	
	pthread_mutex_unlock(&s->mutex);

}


Syncer* s;






void* print_odds(void* arg){

	
	for(int i=1; i<=100; i+=2){
		lock(s,1);
		printf("odd: %d\n", i);
		unlock(s,1);
	}


	return NULL;
}

void* print_evens(void* arg){

	

	for(int i=2; i<=100; i+=2){
		lock(s,2);
		printf("even: %d\n", i);
		unlock(s,2);
	}
	


	return NULL;
}

int ind=0;

void* print_primes(void* arg){
	while (1) {
		lock(s, 3);

		while (ind <= 100 && primes[ind] == 0) ind++;

		if (ind > 100) {
			s->prime_done = 1;
			unlock(s, 3);
			break;
		}

		printf("prime: %d\n", ind);
		ind++;

		unlock(s, 3);
	}
	return NULL;
}




int main(){

	signal(SIGINT, sig);
	
	fillPrimes();
	
	
	s= (Syncer*)calloc(1, sizeof(Syncer));
	
	
	init(s);
	

	pthread_t oddt;
	pthread_t event;
	pthread_t primet;
	
	/*
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	*/
	
	
	pthread_create(&oddt, NULL, print_odds, NULL);
	pthread_create(&event, NULL, print_evens, NULL);
	pthread_create(&primet, NULL, print_primes, NULL);
	
	pthread_join(oddt, NULL);
	pthread_join(event, NULL);
	pthread_join(primet, NULL);
	
	destroy(s);
	free(s);
	s=NULL;
	
	return 0;
}






