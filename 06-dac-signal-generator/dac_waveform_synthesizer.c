#include "LPC17xx.h"
#include "math.h"

#define DAC_BIAS       0x00010000U
#define NUM_MUESTRAS   50U
#define PI             3.14159265358979
#define PCLK_TIMER0_HZ 50000000UL

void DACInit(void);
void InicializaArraySenoidal(void);
void InicializaArrayCuadrada(void);
void InicializaArraySierra(void);
void ConfiguraGPIO(void);
void ConfiguraTimer0(void);
void ConfiguraInterrupciones(void);
uint8_t LeerFrecuencia(void);
void TIMER0_IRQHandler(void);
void EINT1_IRQHandler(void);
void EINT2_IRQHandler(void);
static uint32_t CalcularMR0(uint32_t freq_hz);

extern uint16_t OndaSenoidal[NUM_MUESTRAS];
extern uint16_t OndaCuadrada[NUM_MUESTRAS];
extern uint16_t OndaSierra[NUM_MUESTRAS];
extern volatile uint8_t ContadorMuestras;
extern volatile uint8_t FrecuenciaKhz;
extern volatile uint8_t TipoOnda;
extern uint8_t PR;

uint16_t OndaSenoidal[NUM_MUESTRAS];
uint16_t OndaCuadrada[NUM_MUESTRAS];
uint16_t OndaSierra[NUM_MUESTRAS];
volatile uint8_t ContadorMuestras = 0;
volatile uint8_t FrecuenciaKhz = 0;
volatile uint8_t TipoOnda = 0; // 0: Senoidal, 1: Cuadrada, 2: Sierra
uint8_t PR = 0;

int main(void)
{
	DACInit();
	InicializaArraySenoidal();
	InicializaArrayCuadrada();
	InicializaArraySierra();
	ConfiguraGPIO();
	ConfiguraTimer0();
	ConfiguraInterrupciones();
	while (1);
}

void DACInit(void)
{
	// Configuramos el pin P0.26 como salida DAC (AOUT): PINSEL1 bits 21:20 = 10
	LPC_PINCON->PINSEL1 &= ~(0x3U << 20);
	LPC_PINCON->PINSEL1 |= (0x2U << 20);
}

void InicializaArraySenoidal(void)
{
	uint16_t i;
	for (i = 0; i < NUM_MUESTRAS; i++)
	{
		OndaSenoidal[i] = (uint16_t)(1023.0 * (0.5 + 0.5 * sin(2.0 * PI * (double)i / (double)NUM_MUESTRAS)));
	}
}

void InicializaArrayCuadrada(void)
{
	uint16_t i;
	for (i = 0; i < NUM_MUESTRAS / 2U; i++)
	{
		OndaCuadrada[i] = 0U;
	}
	for (i = NUM_MUESTRAS / 2U; i < NUM_MUESTRAS; i++)
	{
		OndaCuadrada[i] = 1023U;
	}
}

void InicializaArraySierra(void)
{
	uint16_t i;
	for (i = 0; i < NUM_MUESTRAS; i++)
	{
		OndaSierra[i] = (uint16_t)(((uint32_t)i * 1023U) / (NUM_MUESTRAS - 1U));
	}
}

void ConfiguraGPIO(void)
{
	// P1.21..P1.24: GPIO (00), pull-up (00) y entrada (0) sin afectar otros pines
	LPC_PINCON->PINSEL3  &= ~(0xFFU << 10);
	LPC_PINCON->PINMODE3 &= ~(0xFFU << 10);
	LPC_GPIO1->FIODIR    &= ~(0x0FU << 21);

	// P2.11 y P2.12: GPIO inicialmente (00), pull-up (00) y entrada (0) sin afectar otros pines
	LPC_PINCON->PINSEL4  &= ~(0x0FU << 22);
	LPC_PINCON->PINMODE4 &= ~(0x0FU << 22);
	LPC_GPIO2->FIODIR    &= ~(0x03U << 11);
}

uint8_t LeerFrecuencia(void)
{
	return (uint8_t)((LPC_GPIO1->FIOPIN >> 21) & 0x0FU);
}

static uint32_t CalcularMR0(uint32_t freq_hz)
{
	uint32_t denom = freq_hz * NUM_MUESTRAS * ((uint32_t)PR + 1U);
	uint32_t ticks = (PCLK_TIMER0_HZ + (denom / 2U)) / denom;
	return (ticks > 0U) ? (ticks - 1U) : 0U;
}

void ConfiguraTimer0(void)
{
	LPC_SC->PCONP |= (1U << 1);         // Habilitar alimentacion Timer0
	LPC_SC->PCLKSEL0 &= ~(0x3U << 2);
	LPC_SC->PCLKSEL0 |= (0x2U << 2);    // PCLK_TIMER0 = CCLK/2 = 50 MHz (20 ns/tick)

	LPC_TIM0->PR  = PR;
	LPC_TIM0->MR0 = CalcularMR0(100U);  // Frecuencia inicial: 100 Hz
	LPC_TIM0->MCR |= (3U << 0);         // Interrumpir y resetear TC al alcanzar MR0

	LPC_TIM0->TCR |= (1U << 1);         // Resetear Timer0
	LPC_TIM0->TCR &= ~(1U << 1);        // Quitar reset
	LPC_TIM0->TCR |= (1U << 0);         // Arrancar Timer0
}

void TIMER0_IRQHandler(void)
{
	uint16_t muestra;
	LPC_TIM0->IR = (1U << 0);

	switch (TipoOnda)
	{
		case 0:
			muestra = OndaSenoidal[ContadorMuestras];
			break;
		case 1:
			muestra = OndaCuadrada[ContadorMuestras];
			break;
		default:
			muestra = OndaSierra[ContadorMuestras];
			break;
	}

	LPC_DAC->DACR = ((uint32_t)muestra << 6) | DAC_BIAS;

	ContadorMuestras++;
	if (ContadorMuestras >= NUM_MUESTRAS)
	{
		ContadorMuestras = 0U;
	}
}

void EINT1_IRQHandler(void)
{
	LPC_SC->EXTINT = (1U << 1); // Borrar flag EINT1
	TipoOnda++;
	if (TipoOnda > 2U)
	{
		TipoOnda = 0U;
	}
}

void EINT2_IRQHandler(void)
{
	LPC_SC->EXTINT = (1U << 2); // Borrar flag EINT2
	FrecuenciaKhz = LeerFrecuencia();
	if (FrecuenciaKhz == 0U)
	{
		LPC_TIM0->MR0 = CalcularMR0(100U);
	}
	else
	{
		LPC_TIM0->MR0 = CalcularMR0((uint32_t)FrecuenciaKhz * 1000U);
	}
	// Reiniciar TC para evitar esperar desbordamiento si el nuevo MR0 es menor que TC
	LPC_TIM0->TCR |= (1U << 1);
	LPC_TIM0->TCR &= ~(1U << 1);
}

void ConfiguraInterrupciones(void)
{
	// P2.11 como EINT1 (bits 23:22 = 01) y P2.12 como EINT2 (bits 25:24 = 01)
	LPC_PINCON->PINSEL4 &= ~(0x0FU << 22);
	LPC_PINCON->PINSEL4 |= (1U << (11U * 2U)) | (1U << (12U * 2U));

	// Prioridades con desalojo: TIMER0 (1) > EINT1 (2) > EINT2 (3)
	NVIC_SetPriorityGrouping(2U);
	NVIC_SetPriority(TIMER0_IRQn, 1U);
	NVIC_SetPriority(EINT1_IRQn, 2U);
	NVIC_SetPriority(EINT2_IRQn, 3U);

	// Sensible a flanco descendente en EINT1 y EINT2
	LPC_SC->EXTMODE  |= (1U << 1) | (1U << 2);
	LPC_SC->EXTPOLAR &= ~((1U << 1) | (1U << 2));

	LPC_SC->EXTINT = (1U << 1) | (1U << 2);
	NVIC_ClearPendingIRQ(EINT1_IRQn);
	NVIC_ClearPendingIRQ(EINT2_IRQn);

	NVIC_EnableIRQ(EINT1_IRQn);
	NVIC_EnableIRQ(EINT2_IRQn);
	NVIC_EnableIRQ(TIMER0_IRQn);
}
