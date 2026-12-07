#include "LPC17xx.H"

// Codigos 7 segmentos anodo comun digitos 0 a 9
const uint8_t BCDto7seg[10] = { 0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x98};
// Codigos mensaje -PrEc-
const uint8_t mensaje[6] = { ~0xBF, ~0xA7, ~0x86, ~0xAF, ~0x8C, ~0xBF};     //-cErP-

// variables
volatile uint8_t  estado =0 ;             //PARA IDENTIFICAR ESTADO ACTUAL (0 o 1)
volatile uint8_t  frecuencia = 3;         //VALOR INICIAL DE LA FRECUENCIA DE PARPADEO LEDS
volatile uint8_t  indice = 0;             // 0,1,2....5  DISPLAY ACTIVO
volatile uint8_t  antirebotes = 0;

volatile int16_t  cuentas_MUX_display = 0, cuentas_frecuencia = 0,cuentas_tiempo=0, segundos=0;  //cuentas par multiplexación Y OTRAS

//ISR de la EINT
void EINT1_IRQHandler() {
  LPC_SC->EXTINT |= (1<<1);  // flag EXTINT

  // sistema antirebotes programado completamente
  if (antirebotes > 0) return;
  antirebotes = 200;  // inicio antirebotes
  // fin antirebotes

	estado=1;
	cuentas_tiempo=18000;
	
}


//ISR de la EINT
void EINT2_IRQHandler()  
{
   LPC_SC->EXTINT |= (1<<2);  // flag EXTINT

  // sistema antirebotes programado completamente
  if (antirebotes > 0) return;
  antirebotes = 200;  // inicio antirebotes
  // fin antirebotes

  if (LPC_GPIO0->FIOPIN & (1 << 10))   		  frecuencia=1;
			else frecuencia=3;
}

void	presentar_en_display()
{
	switch (estado)
		{
			case 0:
				{
					indice++;
					if (indice>5) indice=0;
					LPC_GPIO0->FIOCLR = (0x3F << 4);        // APAGO LOS 6 ANODOS
					LPC_GPIO0->FIOSET = (1<<(indice+4));  
	
					LPC_GPIO2->FIOSET= (0X0FF);        // APAGO LOS SEGMENTOS
					LPC_GPIO2->FIOCLR= (mensaje[indice]);
				}
				break;
				
			case 1:
				{
					LPC_GPIO0->FIOCLR = (0x3F << 4);        // APAGO LOS 6 ANODOS
					LPC_GPIO0->FIOSET = (1 << 4);  
	
					LPC_GPIO2->FIOSET= (0X0FF);        // APAGO LOS  SEGMENTOS
					LPC_GPIO2->FIOCLR= ~(BCDto7seg[segundos]);
				}
				break;
				
			default:
				break;	
		}

}
// ISR del Systick
void SysTick_Handler(void) {
  if (antirebotes > 0) antirebotes--;  // necesario para antirebotes
    
		switch (estado){
			case 0:			// -PrEC-
				{
				cuentas_frecuencia++;
				if (cuentas_frecuencia > (2000/frecuencia))  // INTERRUPCIONES DE SYSTICK PARA CAMBIAR ENCENDIDO/APAGADO 
					{
					cuentas_frecuencia =0;
					LPC_GPIO0->FIOPIN ^= (1<<16);
					}
				}
				break;
				
			case 1:			// Cuenta
				{
					cuentas_tiempo--;
					LPC_GPIO0->FIOCLR =(1<<16);								// Apagamos los otros
					LPC_GPIO0->FIOPIN |=(3<<17);
					segundos = cuentas_tiempo/4000;              // x interrupciones de Systick por segundo
					if (cuentas_tiempo<0)
					{
						estado=0;
					  LPC_GPIO0->FIOPIN &=~(3<<17);
					}
				}
				break;
				
			default:
				break;	
			}
		
		cuentas_MUX_display ++;                       // CADA X INTERRUPCIONES SE MULTIPLEXA
    if (cuentas_MUX_display>4)									// Encendido 1 ms
			{
			cuentas_MUX_display=0;
			presentar_en_display();
			}
}


void Configura_Systick(void) {
  SysTick->LOAD = (100e6 * 0.25 * 1e-3) - 1;
	SysTick->VAL = 0;
	SysTick->CTRL =0x7;
}

void Configura_Pines(void) {
  // Configuracion salidas GPIO P0.4 a P0.9 y entrada P0.10
  LPC_PINCON->PINSEL0 &= ~((3 << (4*2)) | (3 << (5*2)) | (3 << (6*2)) | (3 << (7*2)) | (3 << (8*2)) | (3 << 9*2) | (3 << (10*2)) );
	LPC_PINCON->PINMODE0 &= ~(3 << (10*2));
  LPC_PINCON->PINMODE0 &= ~((1 << (4*2)) | (1 << (5*2)) | (1 << (6*2)) | (1 << (7*2)) | (1 << (8*2)) | (1 << 9*2));
  LPC_PINCON->PINMODE0 |= ((2 << (4*2)) | (2 << (5*2)) | (2 << (6*2)) | (2 << (7*2)) | (2 << (8*2)) | (2 << 9*2));

	LPC_GPIO0->FIODIR |= ((0X3F<<4)|(0x7<<16));
  LPC_GPIO0->FIODIR &= ~(1 << 10);
	LPC_GPIO0->FIOCLR = (0x3F<<0)|(0x7<<16);
	
 // Configuracion salidas GPIO P0.16 a P0.18 
  LPC_PINCON->PINSEL1 &= ~((3 << ((16-16)*2)) | (3 << (17-16)*2) | (3 << ((18-16)*2)) );
  LPC_PINCON->PINMODE1 &= ~(((1 << (16-16)*2)) | (1 << (17-16)*2) | (1 << (18-16)*2));
  LPC_PINCON->PINMODE1 |=  (((2 << (16-16)*2)) | (2 << (17-16)*2) | (2 << (18-16)*2));
	
	// Configuracion salidas GPIO P2.0 a P2.7
  LPC_PINCON->PINSEL4  = ~((3 << 0) | (3 << (1*2)) | (3 << (2*2)) | (3 << (3*2)) | (3 << (4*2)) | (3 << (5*2)) | (3 << (6*2)) | (3 << (7*2)));
  LPC_PINCON->PINMODE4 &= ~((1 << (0 * 2)) | (1 << (1 * 2)) | (1 << (2 * 2)) | (1 << (3 * 2)) | (1 << (4 * 2)) | (1 << 5 * 2)| (1 << 6 * 2)| (1 << 7 * 2));
  LPC_PINCON->PINMODE4 |= ((2 << (0 * 2)) | (2 << (1 * 2)) | (2 << (2 * 2)) | (2 << (3 * 2)) | (2 << (4 * 2)) | (2 << 5 * 2)| (2 << 6 * 2)| (2 << 7 * 2));
  
	LPC_GPIO2->FIODIR |= (0xFF << 0);
	LPC_GPIO2->FIOSET = (0xFF<<0);
}

  void Configura_IRQs(void) {
  // configuracion pin 2.11 (EINT1)
	 LPC_PINCON->PINSEL4 &= ~(3 << (11*2)); 
   LPC_PINCON->PINSEL4 |=   1 << (11*2);     
			
   LPC_SC->EXTMODE  |=  (1<<1);   // por flanco
   LPC_SC->EXTPOLAR &=  ~(1<<1);  // de bajada

  // configuracion pin 2.12 (EINT2)   
	 LPC_PINCON->PINSEL4 &= ~(3 << (12*2)); 
	 LPC_PINCON->PINSEL4 |=   1 << (12*2);     
		
   LPC_SC->EXTMODE  |=  (1<<2);   // por flanco
   LPC_SC->EXTPOLAR &=  ~(1<<2);  // de bajada
   
	 LPC_SC->EXTINT |= (0xF);              //BORRADO FLAG EXTINT
	 NVIC_ClearPendingIRQ(EINT1_IRQn);     //BORRADO DE INT PENDIENTE
	 NVIC_ClearPendingIRQ(EINT2_IRQn);     //BORRADO DE INT PENDIENTE
		
  NVIC_SetPriorityGrouping(4);
  NVIC_SetPriority(SysTick_IRQn, 0x9);
  NVIC_SetPriority(EINT1_IRQn,0xA);
  NVIC_SetPriority(EINT2_IRQn,0xB);
	NVIC_EnableIRQ(EINT1_IRQn);  // Habilitar interrupción EINT1
  NVIC_EnableIRQ(EINT2_IRQn);  // Habilitar interrupción EINT2
}

int main(void)
{
  Configura_Pines();
  Configura_Systick();
  Configura_IRQs();

  while (1);
}
