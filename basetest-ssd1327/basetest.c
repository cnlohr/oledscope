#include "ch32fun.h"
#include <stdio.h>
#include "sintable.h"

// SPI MODE!
// tested with this module:
// https://www.waveshare.com/1.5inch-oled-module.htm
// https://goldenmorninglcd.com/oled-display-module/2.7-inch-128x64-ssd1327-gme12864-115-iic-green-on-black/

#define WAVESHARE_1IN5 1
//#define GM27 1

//#define DO_SPI 1
#define DO_I2C 1

#define I2CDELAY ADD_N_NOPS(6) // Tested OK at 4.  Be safe, set to 8

#if WAVESHARE_1IN5
#define DECIMATEX 0
#define DECIMATEY 0
#elif GM27
#define DECIMATEX 0
#define DECIMATEY 1
#else
#error need to define a functional device.
#endif

#define OLED_DATA PC6
#define OLED_CLOCK PC5
#define OLED_DC PC4
#define OLED_CS PC2
#define OLED_RST PC1

// Reads in on rising clock, MSB first.

static void WriteByte( uint32_t byte )
{
#if DO_SPI
	int i;
	for( i = 0; i < 8; )
	{
		OLEDGPIO->BCR = 1<<OLED_CLOCK;
		funDigitalWrite( OLED_DATA, byte & 0x80 )
		byte <<= 1;
		i++;
		OLEDGPIO->BSHR = 1<<OLED_CLOCK;
	}
	OLEDGPIO->BCR = 1<<OLED_CLOCK;
#else
	// Assumes CLOCK is HIGH, and DATA is don't care.
	for( int i = 0; i < 9 /*Forced aCK*/; )
	{
		funDigitalWrite( OLED_CLOCK, 0 );
		I2CDELAY
		funDigitalWrite( OLED_DATA, !!(byte & 0x80) );
		I2CDELAY
		byte <<= 1;
		i++;
		funDigitalWrite( OLED_CLOCK, 1 );
		I2CDELAY
	}
#endif
}

static void SendCommand( uint32_t is_data, const uint8_t * data, int len )
{
	int i;
#if DO_SPI
	funDigitalWrite( OLED_DC, is_data )
	funDigitalWrite( OLED_CS, 0 )
	for( i = 0; i < len; i++)
	{
		WriteByte( data[i] );
	}
	funDigitalWrite( OLED_CS, 1 )
#else
	funDigitalWrite( OLED_CLOCK, 1 );
	funDigitalWrite( OLED_DATA, 1 );
	I2CDELAY
	funDigitalWrite( OLED_DATA, 0 ); // Start condition

	//WriteByte( is_data ? 0x7c : 0x78 );
	//WriteByte( is_data ? 0x80 : 0x00 );
	WriteByte( 0x78 ); // Assume SA0 = 0
	WriteByte( is_data ? 0x40 : 0x00 );
	for( int i = 0; i < len; i++)
	{
		WriteByte( data[i] );
	}
	funDigitalWrite( OLED_DATA, 0 ); // Setup for stop
	I2CDELAY
	funDigitalWrite( OLED_CLOCK, 0 );
	I2CDELAY
	funDigitalWrite( OLED_CLOCK, 1 );
	I2CDELAY
	funDigitalWrite( OLED_DATA, 1 ); // Stop
	
#endif
}

void SetPixelTo( int x, int y )
{
	uint8_t ramgo[] = {
		// This is for an SSD1306-style
		//0xdc, 0,
		//0xd3, y,
		//0xdc, x,
		0xa1, x,
		0xa2, y
	};
	SendCommand( 0, ramgo, sizeof( ramgo ) );
}

int main()
{
	SystemInit();

	// Enable GPIOs
	funGpioInitAll();
	funDigitalWrite( OLED_DC, 0 ); // set SA0 to 0.

	funPinMode( OLED_DATA, GPIO_CFGLR_OUT_50Mhz_PP );
	funPinMode( OLED_CLOCK, GPIO_CFGLR_OUT_50Mhz_PP );
	funPinMode( OLED_DC, GPIO_CFGLR_OUT_50Mhz_PP );
	funPinMode( OLED_CS, GPIO_CFGLR_OUT_50Mhz_PP );
	funPinMode( OLED_RST, GPIO_CFGLR_OUT_50Mhz_PP );


	funDigitalWrite( OLED_RST, 0 );
	funDigitalWrite( OLED_CS, 1 );
	Delay_Ms( 1 );
	funDigitalWrite( OLED_RST, 1 );
	Delay_Ms( 1 );


	// Initialize display.
	const uint8_t commands[] = {
		#if WAVESHARE_1IN5
			// From waveshare OLED 1in5 https://www.waveshare.com/wiki/1.5inch_OLED_Module
			0xae, //--turn off oled panel

			0x15,    //   set column address
			0x00,    //  start column   0
			0x7f,    //  end column   127

			0x75,    //   set row address
			0x00,    //  start row   0
			0x7f,    //  end row   127

			0x81,  // set contrast control
			0x80,

			0xa0,    // gment remap
			0x51,   //51

			0xa1,  // start line
			0x00,

			0xa2,  // display offset
			0x00,

			0xa4,    // rmal display
			0xa8,    // set multiplex ratio
			0x7f,

			0xb1,  // set phase leghth
			0xf1,

			0xb3,  // set dclk
			0x00,  //80Hz:0xc1 90Hz:0xe1   100Hz:0x00   110Hz:0x30 120Hz:0x50   130Hz:0x70     01

			0xab,  //
			0x01,  //

			0xb6,  // set phase leghth
			0x0f,

			0xbe,
			0x0f,

			0xbc,
			0x08,

			0xd5,
			0x62,

			0xfd,
			0x12,

			0xaf, // Display on.
#elif GM27
			// Initialization for 128x64
			0xae,
			0x15, 0x00, 0x7f,
			0x75, 0x00, 0x3f,
			0xa0, 0x53,
			0x81, 0xa0,
			0xa8, 0x3f,
			0xa1, 0x00,
			0xa2, 0x40,
			0xa0, 0x53,
			0xab, 0x01,
			0xa4,
			0xb1, 0x29,
			0xb3, 0xa1,
			0xb8, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0D, 0x10, 0x12, 0x14, 0x16, 0x18, 0x1C, 0x20, 0x24, 0x3C,
			0xb6, 0x05,
			0xbc, 0x07,
			0xbe, 0x07,
			0xd5, 0x62,
			0xfd, 0x12,
			0xaf
#else
			#error need to configure startup code for this OLED.
#endif

	};
	SendCommand( 0, commands, sizeof( commands ) );
	Delay_Ms( 250 );


	// Configure grey table to be speedy.
	uint8_t speedygray[17] = { 0xb8 };
	int i;
	for( i = 0; i < 16; i++ )
	{
		speedygray[i+1] = (i>8)?0x8:0;
	}
	SendCommand( 0, speedygray, sizeof(speedygray) );


	// Write into RAM  (draw a diagonal line)
	for( i = 0; i < 128; i++ )
	{
		uint8_t ramwriteprepare[] = {
			0x75,
			i, i,
			//0x00 | (i&0xf), // Row Low-address
			//0x10 | (i>>4), // Row High-address
			0x15,
			0x00, 0xff, // 0..128
		};
		// Write out row of data
		SendCommand( 0, ramwriteprepare, sizeof( ramwriteprepare ) );
		uint8_t data[64] = { 0 };

		// Tricky: Make first 2 rows black so we can turn off the pixel if we want.
		// This creates the diagonal line.
		int pxloc = i-2;
		if( pxloc >= 0 )
		{
			data[pxloc>>1] = 0xf<<(4-(pxloc&1)*4);
		}

		SendCommand( 1, data, sizeof( data ) );
	}

	uint8_t force_two_row_mode[] = {
		0xB6, 0x01,
		0xB1, 0x61, // Trade-off between brightness and speed.
		0xb3, 0xf0, // Fastest possible clock configuration
		0xa8, 1, // Set MUX ratio (Actually # of lines to scan) (But it's this + 1)
	};
	SendCommand( 0, force_two_row_mode, sizeof( force_two_row_mode ) );

	int x = 128>>DECIMATEX, y = 0;
	int yspeed = 1;
	int yspeed_direction = 0;
	int ofs = 0;

	while(1)
	{
		//ofs += 128;
		SetPixelTo( sintable127[((x>>16)+ofs)&0x1ff]>>DECIMATEX, sintable127[((y>>16)+ofs)&0x1ff]>>DECIMATEY );
		Delay_Us( 80 );
		x+=65536; y += yspeed;

		if( yspeed_direction == 0 )
			yspeed++;
		else
			yspeed--;
		if( yspeed == 262144 ) yspeed_direction = 1;
		if( yspeed == 1 ) yspeed_direction = 0;
	}
}
