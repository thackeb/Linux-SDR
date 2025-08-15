#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h> 
#include <fcntl.h> 
#include <unistd.h>
#define _BSD_SOURCE
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include<netinet/in.h>
#include<stddef.h>
#include <unistd.h>

#include <pthread.h>
#include <string.h> 

#define PORT 25344
#define MAXLINE 1000

#define RADIO_TUNER_FAKE_ADC_PINC_OFFSET 0
#define RADIO_TUNER_TUNER_PINC_OFFSET 1
#define RADIO_TUNER_CONTROL_REG_OFFSET 2
#define RADIO_TUNER_TIMER_REG_OFFSET 3
#define RADIO_PERIPH_ADDRESS 0x43c00000


volatile unsigned int * get_a_pointer(unsigned int phys_addr);
void radioTuner_tuneRadio(volatile unsigned int *ptrToRadio, float tune_frequency);
void radioTuner_setAdcFreq(volatile unsigned int* ptrToRadio, float freq);
void play_tune(volatile unsigned int *ptrToRadio, float base_frequency);
void print_benchmark(volatile unsigned int *periph_base);
void start_streaming(volatile unsigned int *periph_base);
void configure_codec(void);
void print_menu(void);

void change_volume(int amount);
uint32_t cur_freq=50000;
uint32_t tun_freq = 50000;
uint32_t tun_phase_incr = 53687;
uint32_t cur_phase_incr=53687;
int8_t cur_volume=0b101111001;

char ip_addr[16];

struct __attribute__((packed))udp_packet{
	uint16_t seq_num;
	int32_t data[256];
};

int main()
{
	memset(ip_addr,0,16);
	memcpy(ip_addr, "192.168.1.178", 15);
// first, get a pointer to the peripheral base address using /dev/mem and the function mmap
    volatile unsigned int *my_periph = get_a_pointer(RADIO_PERIPH_ADDRESS);	
	printf("\r\n\r\n\r\nLab 7 BLAKE THACKER - Linux SDR with ethernet\n\r");
	printf("Configuring codec\n");
	 configure_codec();
	printf("Codec configured\n");
	
	radioTuner_tuneRadio(my_periph,tun_freq);
	radioTuner_setAdcFreq(my_periph,cur_freq);
	
	print_menu();
	char user_input;
	*(my_periph+RADIO_TUNER_CONTROL_REG_OFFSET) = 0; // make sure radio isn't in reset
    pthread_t server_thread = NULL;
	while(1){
		scanf("%c",&user_input);
		if(user_input == "\n"){
			continue;
		}
		 switch(user_input){
                case '1': //set freq
					printf("Enter new ADC Frequency: ");
					scanf("%d",&cur_freq);
					radioTuner_setAdcFreq(my_periph,cur_freq);
                break;
                case 'u': //increase by 100hz
					cur_freq = cur_freq +100;
                    radioTuner_setAdcFreq(my_periph,cur_freq);
                break;
                case 'U': //increase by 1000hz
                   cur_freq = cur_freq +1000;
				   radioTuner_setAdcFreq(my_periph,cur_freq);
                   
                break;
                case 'd'://decrease by 100hz
                    cur_freq = cur_freq -100;
					radioTuner_setAdcFreq(my_periph,cur_freq);
                break;
                case 'D'://decrease by 1000hz
                    cur_freq = cur_freq -1000;
					radioTuner_setAdcFreq(my_periph,cur_freq);
                break;
                case 't'://set tune freq
                case 'T'://
                    printf("Enter new Tune freq: ");
					scanf("%d",&tun_freq);
					radioTuner_tuneRadio(my_periph,tun_freq);
                break;

                case '-'://Decrease Volume
                   change_volume(-1);
                break;
                case '+'://Increase Volume
                    change_volume(1);
                break;
				case 's'://start streaming
					pthread_create(&server_thread, NULL, start_streaming, my_periph);
				break;
				case 'S': //stop streaming
					if(server_thread != NULL){
						pthread_cancel(server_thread);
						// Wait for the thread to terminate
						pthread_join(server_thread, NULL);  
						server_thread = NULL;
					}
					printf("Not streaming over ethernet\n");
				break;
				case 'c':  //change ip address
					memset(ip_addr,0,16);
					printf("enter new ip addr (xxx.xxx.xxx.xxx):");
					scanf("%s",&ip_addr);
					break;
                case 'r'://reset
                   
                    
                    
                    
                case '6'://exit 
				return;
                break;
                default:
                    print_menu();
            }
				
    }
	
	
  
     *(my_periph+RADIO_TUNER_CONTROL_REG_OFFSET) = 0; // make sure radio isn't in reset
    printf("Tuning Radio to 100kHz\n\r");
    radioTuner_tuneRadio(my_periph,100000);
    printf("Playing Tune at near 100kHz\r\n");
    play_tune(my_periph,100000);
    print_benchmark(my_periph); 
    return 0;
}

// the below code uses a device called /dev/mem to get a pointer to a physical
// address.  We will use this pointer to read/write the custom peripheral
volatile unsigned int * get_a_pointer(unsigned int phys_addr)
{

	int mem_fd = open("/dev/mem", O_RDWR | O_SYNC); 
	void *map_base = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, phys_addr); 
	volatile unsigned int *radio_base = (volatile unsigned int *)map_base; 
	return (radio_base);
}


void radioTuner_tuneRadio(volatile unsigned int *ptrToRadio, float tune_frequency)
{
	float pinc = (-1.0*tune_frequency)*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_TUNER_PINC_OFFSET)=(int)pinc;
}

void radioTuner_setAdcFreq(volatile unsigned int* ptrToRadio, float freq)
{
	float pinc = freq*(float)(1<<27)/125.0e6;
	*(ptrToRadio+RADIO_TUNER_FAKE_ADC_PINC_OFFSET) = (int)pinc;
}

void play_tune(volatile unsigned int *ptrToRadio, float base_frequency)
{
	int i;
	float freqs[16] = {1760.0,1567.98,1396.91, 1318.51, 1174.66, 1318.51, 1396.91, 1567.98, 1760.0, 0, 1760.0, 0, 1760.0, 1975.53, 2093.0,0};
	float durations[16] = {1,1,1,1,1,1,1,1,.5,0.0001,.5,0.0001,1,1,2,0.0001};
	for (i=0;i<16;i++)
	{
		radioTuner_setAdcFreq(ptrToRadio,freqs[i]+base_frequency);
		usleep((int)(durations[i]*500000));
	}
}


void print_benchmark(volatile unsigned int *periph_base)
{
    // the below code does a little benchmark, reading from the peripheral a bunch 
    // of times, and seeing how many clocks it takes.  You can use this information
    // to get an idea of how fast you can generally read from an axi-lite slave device
    unsigned int start_time;
    unsigned int stop_time;
    start_time = *(periph_base+RADIO_TUNER_TIMER_REG_OFFSET);
    for (int i=0;i<2048;i++)
        stop_time = *(periph_base+RADIO_TUNER_TIMER_REG_OFFSET);
	unsigned int clock_cycles = stop_time-start_time;
    printf("Elapsed time in clocks = %u\n",clock_cycles);
	
	
   
    // please insert your code here for calculate the actual throughput in Mbytes/second
    // how much data was transferred? How long did it take?
    unsigned int bytes_transferred = 2048*4; // change obviously
	float time_spent = clock_cycles*.000000008; // change obviously
	float throughput=bytes_transferred/clock_cycles; 
    
    printf("You transferred %f bytes of data in %f seconds\n",bytes_transferred,time_spent);
    printf("Measured Transfer throughput = %f Mbytes/sec\n",throughput);
}



void print_menu(void){
    printf("\n******FPGA LAB AUDIO MENU******\n");
    printf("Current frequency is %dHz with a phase increment of 0x%X\n",cur_freq,cur_phase_incr);
    printf("Current Tunning frequency is %dHz with a phase increment of 0x%X\n",tun_freq,tun_phase_incr);
	printf("Stream set to ip of %s and port %d\n",ip_addr,PORT);
    printf("c.) change IP addr \n");
	printf("s.) stream ethernet \n");
	printf("S.) Stop ethernet stream\n");
    printf("1.)Set Frequency () \n");
    printf("u.)Increase Frequency by 100hz\n");
    printf("U.)Increase Frequency by 1000hz \n");
    printf("d.)Decrease Frequency by 100hz\n");
    printf("D.)Decrease Frequency by 1000hz \n");
    printf("T.)To set tune Freq \n");
    printf("+.)Increase Volume \n");
    printf("-.)Decrease Volume \n");
    printf("6.)Exit \n");
}

void start_streaming(volatile unsigned int *periph_base){

	struct udp_packet packet;
	uint16_t counter = 0;
	uint8_t buffer[sizeof(struct udp_packet)];
	
	int sockfd, n;
    struct sockaddr_in servaddr;
	uint32_t data = 0;
	int connected = 0;
	// clear servaddr
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_addr.s_addr = inet_addr(ip_addr);
    servaddr.sin_port = htons(PORT);
    servaddr.sin_family = AF_INET;
    
    // create datagram socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

	printf("Size of UDP packet is %d\n", sizeof(struct udp_packet));
	printf("UDP server started, waiting for server\n");
     // create datagram socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    while (!connected){
    // connect to server
    if(connect(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
    {
        printf("\n Error : Connect Failed \n");
        connected = 0;
    }
	else{
		connected = 1;
		printf("Connected to server\n");
	}
	
	}

	while(1){
		packet.seq_num = counter;
		for(int i = 0; i <256; i++){
			packet.data[i] = *(periph_base+RADIO_TUNER_CONTROL_REG_OFFSET);
		}
		memcpy(buffer, &packet,sizeof(struct udp_packet));
		sendto(sockfd, buffer, sizeof(struct udp_packet), 0, (struct sockaddr*)NULL, sizeof(servaddr));
		if(counter +1 == 65535){
			counter=0;
		}
		else{
		counter++;
		}
	}
    
	pthread_exit(NULL);
}

void configure_codec(void){
	system("i2cset -y 0 26 30 0");
	system("i2cset -y 0 26 12 0x37");
	system("i2cset -y 0 26 0 0x80");
	system("i2cset -y 0 26 2 0x80");
	system("i2cset -y 0 26 4 0x79");
	system("i2cset -y 0 26 6 0x79");
	system("i2cset -y 0 26 8 0x10");
	system("i2cset -y 0 26 10 0");
	system("i2cset -y 0 26 14 2");
	system("i2cset -y 0 26 16 0");
	system("i2cset -y 0 26 12 0x27");
	system("i2cset -y 0 26 18 0x1");
	
}


void change_volume(int amount){
    int status;
    if(amount ==-1 ){
        cur_volume = cur_volume -0b000000001 ;
    }
    else{
        cur_volume = cur_volume +0b000000001 ;
    }
    cur_volume = cur_volume + amount;
	
	char command_1[30];
	char command_2[30];
	sprintf(command_1,"i2cset -y 0 26 4 0x%x", cur_volume);
	sprintf(command_2,"i2cset -y 0 26 6 0x%x", cur_volume);
	printf("Executing %s", command_1);
    system(command_1);
	system(command_2);

}

