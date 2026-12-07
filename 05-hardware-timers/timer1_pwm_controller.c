/*-------------------------------------------------------------------------
 * Nombre:    Timer1_Ejemplo.c 
 *-----------------------------------------------------------------------*/

#include "LPC17xx.H"
void inicializa(void) {

	LPC_SC->PCONP |= 1 << 2;   		// Conectar la alimentación al Timer1
	
  LPC_GPIO1->FIODIR |= (1 << 29);  // P1.29 definido como salida
	LPC_GPIO2->FIODIR &= ~(3 << 10);		// P2.10 y P2.11 entradas
	
  LPC_SC->PCLKSEL0 &= ~(1 << 4);
  LPC_SC->PCLKSEL0 |= 1 << 5;      // Clock para el Timer = CCLK/2 = 50 Mhz
	
  LPC_TIM1->MR0 = 2000;								// 20 ns cada pulso -> 200 us
	LPC_TIM1->MR1 = 10000;
	
  LPC_TIM1->MCR = (1 << 0) | (1 << 3) | (1 << 4);             // MR0 interrumpe, MR1 interrumpe y resetea
                                   
  LPC_TIM1->PR = 0;           
                                
  LPC_TIM1->TCR |= 1 << 1;      // Resetear Timer
  LPC_TIM1->TCR &= ~(1 << 1);   // Se vuelve a poner a 0 para eliminar el Reset
  NVIC_EnableIRQ(TIMER1_IRQn);  // Habilitar interrupción Timer
  
	//LPC_TIM1->TCR = 1;
}

void TIMER1_IRQHandler(void) {

  if ((LPC_TIM1->IR & 0x01) == 0x01){  // Si se ha interrumpido por MR0     
    LPC_TIM1->IR |= 1 << 0;           // Borrar flag de interrupción MR0
		LPC_GPIO1->FIOCLR = 1 << 29;      // Ponemos a nivel bajo
  }
	
	if ((LPC_TIM1->IR & (1<<1))){				// MR1 interrumpe
		LPC_TIM1->IR |= 1 << 1;						// Resetear flag
		LPC_GPIO1->FIOSET = 1 << 29;
		
		unsigned int estado = 0;
		
		estado = (LPC_GPIO2->FIOPIN >> 10) & 0x3;
		
		switch(estado){
			case 0:
				LPC_TIM1->MR0 = 9000;
				break;
			
			case 1:
				LPC_TIM1->MR0 = 6500;
				break;
			
			case 2:
				LPC_TIM1->MR0 = 4000;
				break;
			
			case 3:
				LPC_TIM1->MR0 = 1500;
				break;
		}
	}
  
}

int main(void) {
  inicializa();
  LPC_TIM1->TCR |= 1 << 0;      // Arrancar el Timer
  while (1)
    ;
}

