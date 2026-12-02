#include "reg52.h"

#define smg_dx P0

sbit LSA=P2^2;
sbit LSB=P2^3;
sbit LSC=P2^4;
sbit LED1=P2^0;
sbit LED2=P2^1;
sbit LED6=P2^5;
sbit LED7=P2^6;
sbit LED8=P2^7;
sbit KEY1=P3^1;
sbit KEY2=P3^0;
sbit KEY3=P3^2;
sbit KEY4=P3^3;

typedef unsigned char u8;
typedef unsigned int u16;

u8 smg_num[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
u16 year1=0,year10=0,year100=0,year1000=0,year;
u16 month10=0,month1=1,month;
u16 day10=0,day1=1,day;
u16 hour10=0,hour1=0,alarm_hour10=0,alarm_hour1=0;
u16 minute10=0,minute1=0,alarm_minute10=0,alarm_minute1=0;
u16 second10=0,second1=0,alarm_second10=0,alarm_second1=0;
u8 state=0,leap=0,set=0,flag=0;

void real_date()
{
	year=year1+10*year10+100*year100+1000*year1000;
	month=month1+10*month10;
	day=day1+10*day10;
	if((year%4==0 && year%100!=0) || year%400==0) leap=1;
	else leap=0;
}

void delay_10us(u16 t)
{
	while(t--);
}

void Timer0_Set()
{
	TMOD&=0xF0;
	TMOD|=0x01;
	TH0=(int)(65536-50000/1.085)/256;
	TL0=(int)(65536-50000/1.085)%256;
	ET0=1;
	EA=1;
	TR0=1; 
}

void state_change()
{
	if(KEY1==0)
	{
		delay_10us(1000);
		if(KEY1==0)
		{
			while(KEY1==0);
			state++;
			if(state==3) state=0;
		}
	}
}

void num_set1()
{
	if(KEY2==0)
	{
		delay_10us(1000);
		if(KEY2==0)
		{
			while(KEY2==0);
			if(set==0) 
			{
				set=1;
				TR0=0;
			}
			else
			{
				set=0;
				flag=0;
				TR0=1;
			}
		}
	}
}

void num_set2()
{
	if(KEY3==0 && set==1)
	{
		delay_10us(1000);
		if(KEY3==0 && set==1)
		{
			while(KEY3==0);
			flag++;
			if(state==0 && flag==9) flag=0;
			if((state==1 || state==2) && flag==7) flag=0;	
		}
	}
}

void LED_display()
{
	if(flag==1) {LED1=1;LED6=1;LED7=1;LED8=0;}
	if(flag==2) {LED1=1;LED6=1;LED7=0;LED8=1;}
	if(flag==3) {LED1=1;LED6=1;LED7=0;LED8=0;}
	if(flag==4) {LED1=1;LED6=0;LED7=1;LED8=1;}
	if(flag==5) {LED1=1;LED6=0;LED7=1;LED8=0;}
	if(flag==6) {LED1=1;LED6=0;LED7=0;LED8=1;}	
	if(flag==7) {LED1=1;LED6=0;LED7=0;LED8=0;}
	if(flag==8)	{LED1=0;LED6=1;LED7=1;LED8=1;}
}

void num_set3()
{
	if(KEY4==0)
	{
		delay_10us(1000);
		{
			if(KEY4==0)
			{
				while(KEY4==0);
				if(state==0)
				{
					if(flag==1) {day1++;if(day1==10) day1=0;}
					if(flag==2) {day10++;if(day10==4) day10=0;}
					if(flag==3) {month1++;if(month1==10) month1=0;}
					if(flag==4) {month10++;if(month10==3) month10=0;}
					if(flag==5) {year1++;if(year1==10) year1=0;}
					if(flag==6) {year10++;if(year10==10) year10=0;}
					if(flag==7) {year100++;if(year100==10) year100=0;}
					if(flag==8) {year1000++;if(year1000==10) year1000=0;}
				}
				if(state==1)
				{
					if(flag==1) {second1++;if(second1==10) second1=0;}
					if(flag==2) {second10++;if(second10==6) second10=0;}
					if(flag==3) {minute1++;if(minute1==10) minute1=0;}
					if(flag==4) {minute10++;if(minute10==6) minute10=0;}
					if(flag==5) {hour1++;if(hour1==10) hour1=0;}
					if(flag==6) {hour10++;if(hour10==3) hour10=0;}
				}
				if(state==2)
				{
					if(flag==1) {alarm_second1++;if(alarm_second1==10) alarm_second1=0;}
					if(flag==2) {alarm_second10++;if(alarm_second10==6) alarm_second10=0;}
					if(flag==3) {alarm_minute1++;if(alarm_minute1==10) alarm_minute1=0;}
					if(flag==4) {alarm_minute10++;if(alarm_minute10==6) alarm_minute10=0;}
					if(flag==5) {alarm_hour1++;if(alarm_hour1==10) alarm_hour1=0;}
					if(flag==6) {alarm_hour10++;if(alarm_hour10==3) alarm_hour10=0;}
				}
			}
		}
	}
}

void smg_display_date()
{
	u16 i;
	for(i=1;i<=8;i++)
	{
		switch(i)
		{
			case 1:LSC=0;LSB=0;LSA=0;smg_dx=smg_num[day1];delay_10us(100);break;
			case 2:LSC=0;LSB=0;LSA=1;smg_dx=smg_num[day10];delay_10us(100);break;
			case 3:LSC=0;LSB=1;LSA=0;smg_dx=smg_num[month1];delay_10us(100);break;
			case 4:LSC=0;LSB=1;LSA=1;smg_dx=smg_num[month10];delay_10us(100);break;
			case 5:LSC=1;LSB=0;LSA=0;smg_dx=smg_num[year1];delay_10us(100);break;
			case 6:LSC=1;LSB=0;LSA=1;smg_dx=smg_num[year10];delay_10us(100);break;
			case 7:LSC=1;LSB=1;LSA=0;smg_dx=smg_num[year100];delay_10us(100);break;
			case 8:LSC=1;LSB=1;LSA=1;smg_dx=smg_num[year1000];delay_10us(100);break;
		}
		smg_dx=0x00;
		delay_10us(100);	
	}
}

void smg_display_time()
{
	u16 i;
	for(i=1;i<=6;i++)
	{
		switch(i)
		{
			case 1:LSC=0;LSB=0;LSA=0;smg_dx=smg_num[second1];delay_10us(100);break;
			case 2:LSC=0;LSB=0;LSA=1;smg_dx=smg_num[second10];delay_10us(100);break;
			case 3:LSC=0;LSB=1;LSA=0;smg_dx=smg_num[minute1];delay_10us(100);break;
			case 4:LSC=0;LSB=1;LSA=1;smg_dx=smg_num[minute10];delay_10us(100);break;
			case 5:LSC=1;LSB=0;LSA=0;smg_dx=smg_num[hour1];delay_10us(100);break;
			case 6:LSC=1;LSB=0;LSA=1;smg_dx=smg_num[hour10];delay_10us(100);break;
		}
		smg_dx=0x00;
		delay_10us(100);	
	}
}

void smg_display_alarm()
{
	u16 i;
	for(i=1;i<=6;i++)
	{
		switch(i)
		{
			case 1:LSC=0;LSB=0;LSA=0;smg_dx=smg_num[alarm_second1];delay_10us(100);break;
			case 2:LSC=0;LSB=0;LSA=1;smg_dx=smg_num[alarm_second10];delay_10us(100);break;
			case 3:LSC=0;LSB=1;LSA=0;smg_dx=smg_num[alarm_minute1];delay_10us(100);break;
			case 4:LSC=0;LSB=1;LSA=1;smg_dx=smg_num[alarm_minute10];delay_10us(100);break;
			case 5:LSC=1;LSB=0;LSA=0;smg_dx=smg_num[alarm_hour1];delay_10us(100);break;
			case 6:LSC=1;LSB=0;LSA=1;smg_dx=smg_num[alarm_hour10];delay_10us(100);break;
		}
		smg_dx=0x00;
		delay_10us(100);	
	}
}

void alarm()
{
	if(hour10==alarm_hour10 && hour1==alarm_hour1 && minute10==alarm_minute10 && minute1==alarm_minute1)
	{
		LED2=~LED2;
		delay_10us(2000);
	}
}

void main()
{	Timer0_Set();
	while(1)
	{	
		state_change();
		if(state==0) smg_display_date();
		if(state==1) smg_display_time();
		if(state==2) smg_display_alarm();
		LED_display();
		num_set1();
		num_set2();
		num_set3();
		alarm();
	}
}

void Timer0() interrupt 1
{
	static u16 i=0;
	TH0=(int)(65536-50000/1.085)/256;
	TL0=(int)(65536-50000/1.085)%256;
	i++;
	if(i==20)
	{
		i=0;
		second1++;
		if(second1==10)
		{
			second1=0;
			second10++;
			if(second10==6)
			{
				second10=0;
				minute1++;
				if(minute1==10)
				{
					minute1=0;
					minute10++;
					if(minute10==6)
					{
						minute10=0;
						hour1++;
						if(hour1==10)
						{
							hour1=0;
							hour10++;
						}
						if(hour10==2 && hour1==4)
						{
							hour1=0;
							hour10=0;
							day1++;
							if(day1==10)
							{
								day1=0;
								day10++;
							}
							real_date();
							if(day==32 && (month==1 || month==3 || month==5 || month==7 || month==8 || month==10 || month==12))
							{
								day1=1;
								day10=0;
								month1++;
								if(month==13)
								{
									month10=0;
									month1=1;
									year1++;
									if(year1==10)
									{
										year1=0;
										year10++;
										if(year10==10)
										{
											year10=0;
											year100++;
											if(year100==10)
											{
												year100=0;
												year1000++;
												if(year1000==10)
												{
													year1=0;
													year10=0;
													year100=0;
													year1000=0;
												}
											}
										}
									}
								}
							}
							if(day==31 && (month==4 || month==6 || month==9 || month==11))
							{
								day1=1;
								day10=0;
								month1++;
								if(month1==10)
								{
									month1=0;
									month10++;
								}
							}
							if(day==29 && month==2 && leap==0)
							{
								day1=1;
								day10=0;
								month1++;
							}
							if(day==30 && month==2 && leap==1)
							{
								day1=1;
								day10=0;
								month1++;
							}	
						}
					}
				}
			}
		}
	}
}