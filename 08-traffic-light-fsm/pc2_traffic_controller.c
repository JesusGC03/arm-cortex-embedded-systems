// **************************************************
// **************************************************
//		Practica de Conjunto 2.  JLLG
// **************************************************
// **************************************************
#include <lpc17xx.h>
#include <math.h>
#include <stdbool.h>
// Definicion de pines para los semaforos
// P1.18  S1_ROJO  S2_ROJO
// P1.19  S1_AMARILLO S2_AMARILLO
// P1.20  S1_VERDE  S2_VERDE
// P1.21  S3_ROJO S4_ROJO
// P1.22  S3_AMARILLO S4_AMARILLO
// P1.23  S3_VERDE S4_VERDE
// P0.16  S5_ROJO
// P0.17  S5_AMARILLO
// P0.18  S5_VERDE
// P0.19  S6_ROJO
// P0.20  S6_AMARILLO
// P0.21  S6_VERDE

// Definicion de pines para los displays
// P0.4   A_D0
// P0.5   A_D1
// P0.6   A_D2
// P0.7   A_D3
// P0.8   A_D4
// P0.9   A_D5

// P2.0   a
// P2.1   b
// P2.2   c
// P2.3   d
// P2.4   e
// P2.5   f
// P2.6   g
// P2.7   dp

// Pines para los pulsadores (conectados a EINT2 y EINT3)
// P2.12 (EINT2)   P5_PEATONES
// P2.13 (EINT3)   P6_PEATONES

// Frecuencias de reloj de los periericos
// **************************************************
#define F_Clk_T1 12.5E6 //(Hz)
#define F_Clk_T2 12.5E6  //(Hz)

// Tiempos para cada estado (en unidades de 10 ms)
// **************************************************
#define TIEMPO_VERDE    1000  // 60 segundos
#define TIEMPO_AMARILLO  500   // 5 segundos
#define TIEMPO_VERDE_b  1000   // 20 segundos //#define TIEMPO_PEATONES

// Tiempos para parpadeo
// **************************************************
#define TIEMPO_PARPADEO_AMARILLO 250 //En milisegundos. Cambiar de estado cada 1/4 s
#define TIEMPO_INICIO_PARPADEO_PEATON 1500 //En milisegundos. Define cuando empieza
                                            //a parpadear peaton en verdes desde su.
                                            // encendido. El parpadeo durara 
                                       //TIEMPO_VERDE_b-TIEMPO_INICIO_PARPADEO_PEATON
// Estados del semaforo
// **************************************************
#define  ESTADO0 0  // Calle A verdes, Calle B rojos, peatones rojos
#define  ESTADO1 1  // Calle A amarillos, Calle B rojos
#define  ESTADO2 2  // Calle A (horizontal) rojos, Calle B (vertical) verdes
#define  ESTADO3 3  // Calle A rojo, Calle B amarillo
#define	 ESTADO0b 4 // =Estado0 + peatones S6 verde y S6 ambar con parpadeo
#define	 ESTADO2b 6 // =Estado2 + peatones S5 verde y S5 ambar con parpadeo

// Variables globales
// **************************************************
volatile uint8_t estadoActual = ESTADO0;    // Estado inicial en reset
volatile bool solicitudPeatonesS5 = 0;
volatile bool solicitudPeatonesS6 = 0;
volatile uint32_t temporizadorPeatones = 0;
volatile uint16_t inicioParpadeoPeaton=0; //Variable para acumular el tiempo en el que 
                 //comienza a parpadear el peaton verde al final del ciclo de peatones
volatile uint8_t parpadeoFlag = 0;   //Variable para acumular el tiempo en el que debe
                                          // conmutar el parpadeo amarillo de S5 y S6
volatile uint32_t duracion=TIEMPO_VERDE*10; //Variable para acumular el tiempo restante
                                           //a presentar en display; ESTADO0 DE INICIO.
                               // "*10" porque esa variable se manejara en milisegundos.
volatile uint8_t indice = 0;                // 0,1,2....5  para mux; display activo
const uint8_t BCDto7seg[10] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90};
// Codigos 7 segmentos anodo comun digitos 0 a 9
const uint8_t E = 0x86;           // Codigo mensaje "E"
const uint8_t Menos = 0xBF;       // Codigo mensaje "-"
const uint8_t O = 0x23;           // Codigo mensaje "o."
volatile uint8_t segundos[3];     // Variable para presentar en display
// decenas (2), unidades (1) y decimas(0) de segundo

// Prototipos de funciones
// **************************************************
void InicializarGPIO(void);
void InicializarTimers(void);
void InicializarInterrupciones(void);
//void Inicializar_DAC (void);
void ActualizarLuces(void);
void PresentarenDisplay(void);
void ManejodeParpadeos(void);
void TIMER1_IRQHandler(void);
void TIMER2_IRQHandler(void);
void EINT2_IRQHandler(void);
void EINT3_IRQHandler(void);

// Main
// **************************************************
int main(void) {
    InicializarGPIO();
    InicializarTimers();
    InicializarInterrupciones();
    //  Inicializar_DAC();

    // Configurar prioridades
    NVIC_SetPriorityGrouping(4);
    NVIC_SetPriority(TIMER1_IRQn, 0);
    NVIC_SetPriority(TIMER2_IRQn, 1);
    NVIC_SetPriority(EINT2_IRQn, 4);
    NVIC_SetPriority(EINT3_IRQn, 5);

    // Habilitar interrupciones
    NVIC_EnableIRQ(TIMER1_IRQn);
    NVIC_EnableIRQ(TIMER2_IRQn);
    NVIC_EnableIRQ(EINT2_IRQn);
    NVIC_EnableIRQ(EINT3_IRQn);

    ActualizarLuces();  //iniciar en estado por defecto

    // Activar Timers;
    LPC_TIM1->TCR = 1;
    LPC_TIM2->TCR = 1;

    while(1) {
        // El bucle principal no hace nada, todo se maneja en interrupciones
        __asm("NOP");
        __WFI(); // Modo de espera para ahorrar energia
    }
}

// InicializarGPIO
// **************************************************
void InicializarGPIO(void) {
    // Configurar pines como GPIO(Puertos 0,1 y 2)
    LPC_PINCON->PINSEL0 &= ~(3<<4*2|3<<5*2|3<<6*2|3<<7*2|3<<8*2|3<<9*2);
    LPC_PINCON->PINSEL1 &= ~(3<<(16-16)*2|3<<(17-16)*2|3<<(18-16)*2|3<<(19-16)*2|3<<(20-16)*2|3<<(21-16)*2);
    LPC_PINCON->PINSEL3 &= ~(3<<(18-16)*2|3<<(19-16)*2|3<<(20-16)*2|3<<(21-16)*2|3<<(22-16)*2|3<<(23-16)*2);
    LPC_PINCON->PINSEL4 &= ~(0xFFFF<<0);
    // Configurar pines de salida sin resistencia Pull_x(Puertos 0,1 y 2)
    LPC_PINCON->PINMODE0 &= ~(3<<4*2|3<<5*2|3<<6*2|3<<7*2|3<<8*2|3<<9*2);
    LPC_PINCON->PINMODE0 |= (2<<4*2|2<<5*2|2<<6*2|2<<7*2|2<<8*2|2<<9*2);
    LPC_PINCON->PINMODE1 &= ~(3<<(16-16)*2|3<<(17-16)*2|3<<(18-16)*2|3<<(19-16)*2|3<<(20-16)*2|3<<(21-16)*2);
    LPC_PINCON->PINMODE1 |= (2<<(16-16)*2|2<<(17-16)*2|2<<(18-16)*2|2<<(19-16)*2|2<<(20-16)*2|2<<(21-16)*2);
    LPC_PINCON->PINMODE3 &= ~(3<<(18-16)*2|3<<(19-16)*2|3<<(20-16)*2|3<<(21-16)*2|3<<(22-16)*2|3<<(23-16)*2);
    LPC_PINCON->PINMODE3 |= (2<<(18-16)*2|2<<(19-16)*2|2<<(20-16)*2|2<<(21-16)*2|2<<(22-16)*2|2<<(23-16)*2);
    LPC_PINCON->PINMODE4 &= ~(3<<0*2|3<<1*2|3<<2*2|3<<3*2|3<<4*2|3<<5*2|3<<6*2|3<<7*2);
    LPC_PINCON->PINMODE4 |= (2<<0*2|2<<1*2|2<<2*2|2<<3*2|2<<4*2|2<<5*2|2<<6*2|2<<7*2);

    // Configurar pines de semaforos como salida (Puertos 0, 1 y 2)
    LPC_GPIO0->FIODIR |= (1<<4|1<<5|1<<6|1<<7|1<<8|1<<9|1<<16|1<<17|1<<18|1<<19|1<<20|1<<21);
    LPC_GPIO1->FIODIR |= (1<<18|1<<19|1<<20|1<<21|1<<22|1<<23);
    LPC_GPIO2->FIODIR |= (1<<0|1<<1|1<<2|1<<3|1<<4|1<<5|1<<6|1<<7);
    // Inicializar todos los semaforos en rojo (por seguridad)
    // Apagar S1_AMARILLO | S1_VERDE | S2_AMARILLO | S2_VERDE |
    // S3_AMARILLO | S3_VERDE | S4_AMARILLO | S4_VERDE
    LPC_GPIO1->FIOCLR = (1<<18|1<<19|1<<20|1<<21|1<<22|1<<23);
    // Apagar S5_ROJO | S5_AMARILLO | S5_VERDE | S6_ROJO | S6_AMARILLO | S6_VERDE
    LPC_GPIO0->FIOCLR = (1<<16|1<<17|1<<18|1<<19|1<<20|1<<21);
    LPC_GPIO0->FIOSET = (1<<16|1<<19); // Encender S5_ROJO | S6_ROJO;
    LPC_GPIO1->FIOSET = (1<<18|1<<21);  // Encender S1_ROJO_S2_ROJO | S3_ROJO_S4_ROJO;
}

// InicializarTimers
// **************************************************
void InicializarTimers(void) {
    // Activar Timer1 y configurar reloj
    LPC_SC->PCONP |= (1 << 2);   // Activacion alimentacion de Timer 1
    LPC_SC->PCLKSEL0 |= 3<<4;  // Clock para el Timer1 = CCLK/8
    // Configurar Timer1 para el diagrama de estados usando los 4 MR
    //con tiempo de cuenta de TC de 10 ms (1s/100)
    LPC_TIM1->CTCR = 0x0; //Timer
    LPC_TIM1->PR = F_Clk_T1/100 - 1; // 10ms cada cuenta de TC
    // Configurar los Match Registers para cada transicion de estado en un cliclo por defecto
    LPC_TIM1->MR0 = TIEMPO_VERDE -1;
    LPC_TIM1->MR1 = TIEMPO_VERDE + TIEMPO_AMARILLO - 1;
    LPC_TIM1->MR2 = TIEMPO_VERDE * 2 + TIEMPO_AMARILLO - 1;
    LPC_TIM1->MR3 = TIEMPO_VERDE * 2 + TIEMPO_AMARILLO * 2 - 1;
    // Configurar interrupciones para cada MR
    LPC_TIM1->MCR = (1 << 0) | (1 << 3) | (1 << 6) | (3 << 9); // Interrumpir y reset en  MR3.
    // Reset Timer1. Inicaar Timer1 en main()
    LPC_TIM1->TCR = 0x02;
    LPC_TIM1->TCR = 0x00;

    // Activar Timer2 y configurar reloj
    LPC_SC->PCONP |= (1 << 22);   // Activacion alimentacion de Timer 2
    LPC_SC->PCLKSEL1 |= 3 << 12;  // Clock para el Timer2 = CCLK/8
    // Configurar Timer 2 para multiplexacion displays y parpadeos (1ms)
    LPC_TIM2->CTCR = 0x0; //Timer
    LPC_TIM2->PR = 0;
    // Configurar Match Register
    LPC_TIM2->MR0 = F_Clk_T2/1000 - 1; // 1 ms
    // Configurar interrupciones para cada MR
    LPC_TIM2->MCR = 3; // Interrumpir y reset en  MR0
    // Reset Timer2. Inicar Timer2 en main()
    LPC_TIM2->TCR = 0x02;
    LPC_TIM2->TCR = 0x00;
}

// InicializarInterrupciones EINT
// **************************************************
void InicializarInterrupciones(void) {
    // Configurar EINT2 (P2.12) para el pulsador P5
    LPC_PINCON->PINSEL4 |= (1 << 12*2);  // P2.12 como EINT2
    LPC_PINCON->PINSEL4 &= ~(1<<((12*2)+1)); // P2.12 como EINT2
    LPC_SC->EXTMODE |= (1 << 2);  // Flanco de bajada para EINT2
    LPC_SC->EXTPOLAR &= ~(1<<2);      // Flanco de bajada
    LPC_SC->EXTINT |= (1 << 2);          // Limpiar flag
    NVIC_ClearPendingIRQ(EINT2_IRQn);

    // Configurar EINT3 (P2.13) para el pulsador P6
    LPC_PINCON->PINSEL4 |= (1 << 13*2);  // P2.13 como EINT3
    LPC_PINCON->PINSEL4 &= ~(1<<((13*2)+1)); // P2.13 como EINT3
    LPC_SC->EXTMODE |= (1 << 3);  // Flanco de bajada para EINT3
    LPC_SC->EXTPOLAR &= ~(1<<3);     // Flanco de bajada
    LPC_SC->EXTINT |= (1<<3);         // Limpiar flag
    NVIC_ClearPendingIRQ(EINT3_IRQn);
}

// Handler TIMER1
// **************************************************
void TIMER1_IRQHandler(void) {
    // Determinar que MR causa la interrupcion
    switch(LPC_TIM1->IR & 0xF) {
        case 1:
            LPC_TIM1->IR |= (1 << 0);     // Limpiar flag
            if (estadoActual == ESTADO0b) {
                LPC_TIM1->MR0=TIEMPO_VERDE-1;
                parpadeoFlag=0;           //Desactivar parpadeo amarillo
                estadoActual= ESTADO0;
            }
                else{
                    estadoActual = ESTADO1;
                    duracion=TIEMPO_AMARILLO*10; //Variable para acumular el tiempo restante
                    //*10 porque esa variable se maneja en milisegundos
                }
                    break;
        case 2:
            LPC_TIM1->IR |= (1 << 1);      // Limpiar flag
            if (solicitudPeatonesS5) {
                LPC_TIM1->MR2 = TIEMPO_VERDE + TIEMPO_AMARILLO + TIEMPO_VERDE_b - 1;
                estadoActual = ESTADO2b;
                parpadeoFlag=1;            // Activar parpadeo amarillo
                inicioParpadeoPeaton=0;  // Acumular hasta parpadeo peaton verde
                duracion = TIEMPO_VERDE * 10; // Es la variable para acumular el tiempo restante
                                            //*10 porque esa variable se maneja en milisegundos
                NVIC_ClearPendingIRQ(EINT2_IRQn);
				solicitudPeatonesS5 = 0;
            }
                else{
                    LPC_TIM1->MR2 = TIEMPO_VERDE * 2 + TIEMPO_AMARILLO - 1;
                    estadoActual= ESTADO2;
                    duracion=TIEMPO_VERDE*10;
                }
                    break;
        case 4:
            LPC_TIM1->IR |= (1 << 2);
            if (estadoActual == ESTADO2b) {
                LPC_TIM1->MR2 = TIEMPO_VERDE * 2 + TIEMPO_AMARILLO - 1;
                parpadeoFlag=0;             //Desactivar parpadeo amarillo
                estadoActual= ESTADO2;
            }
                else{
                    estadoActual = ESTADO3;
                    duracion = TIEMPO_AMARILLO * 10;//Variable para acumular el tiempo restante
                                               //n milisegundos
                }
                    break;
        case 8:
            LPC_TIM1->IR |= (1 << 3);
            if (solicitudPeatonesS6) {
                LPC_TIM1->MR0 = TIEMPO_VERDE_b - 1;
                estadoActual= ESTADO0b;
                parpadeoFlag=1;            // Activar parpadeo amarillo
                inicioParpadeoPeaton=0;  // Acumular hasta parpadeo peaton verde
                duracion=TIEMPO_VERDE * 10; //Variable para acumular el tiempo restante
                                     //*10 porque esa variable se maneja en milisegundos
                NVIC_ClearPendingIRQ(EINT3_IRQn);
                solicitudPeatonesS6=0; 

            }
                else{
                    LPC_TIM1->MR0=TIEMPO_VERDE-1;
                    estadoActual= ESTADO0;
                    duracion=TIEMPO_VERDE*10; //Variable para acumular el tiempo restante
                                      //*10 porque esa variable se maneja en milisegundos
                }
                    break;
        default: break;
    }
    ActualizarLuces();
}

// Handler TIMER2
// **************************************************
void TIMER2_IRQHandler(void) {
    if (LPC_TIM2->IR & (1 << 0)) {    // MR0
        LPC_TIM2->IR |= (1 << 0);     // Limpiar flag
        PresentarenDisplay();
        ManejodeParpadeos();
    }
}

// Handler EINT2
// **************************************************
void EINT2_IRQHandler(void) {
    // Limpiar flag de interrupcion
    LPC_SC->EXTINT |= (1 << 2);
    solicitudPeatonesS5 = 1;
}

// Handler EINT3
// **************************************************
void EINT3_IRQHandler(void) {
    // Limpiar flag de interrupcion
    LPC_SC->EXTINT |= (1 << 3);
    solicitudPeatonesS6 = 1;
}

// Actualizacion leds segun ESTADO
// **************************************************
void ActualizarLuces(void) {
    // Apagar todos los semaforos primero
    // Apagar S1_ROJO | S1_AMARILLO | S1_VERDE |S2_ROJO | S2_AMARILLO | S2_VERDE |
    //S3_ROJO | S3_AMARILLO | S3_VERDE |S4_ROJO | S4_AMARILLO | S4_VERDE
    LPC_GPIO1->FIOCLR = (1<<18|1<<19|1<<20|1<<21|1<<22|1<<23);
    // Apagar S5_ROJO | S5_AMARILLO | S5_VERDE |S6_ROJO | S6_AMARILLO | S6_VERDE
    LPC_GPIO0->FIOCLR = (1<<16|1<<17|1<<18|1<<19|1<<20|1<<21);

    // Encender luces segun estado actual
    switch(estadoActual) {
        case ESTADO0:
            // Calle A (horizontal) verde, Calle B (vertical) rojo
            LPC_GPIO1->FIOSET = (1<<20|1<<21);
            // Peatones S5 y S6 en rojo
            LPC_GPIO0->FIOSET = (1<<16|1<<19); //S5_ROJO | S6_ROJO;
            break;
        case ESTADO0b:
            // Calle A verde, Calle B rojo
            LPC_GPIO1->FIOSET = (1<<20|1<<21);
            // Peatones S6 verde y amarillo parpadeante y S5 en rojo
            LPC_GPIO0->FIOSET = (1<<16|1<<20|1<<21); 
						//S5_ROJO|S6_AMARILLO|S6_VERDE
            break;
        case ESTADO1:
            // Calle A amarillo, Calle B rojo
            LPC_GPIO1->FIOSET = (1<<19|1<<21);//S1_AMARILLO | S2_AMARILLO | S3_ROJO | S4_ROJO;
            // Peatones S5 y S6 en rojo
            LPC_GPIO0->FIOSET = (1<<16|1<<19);//S5_ROJO | S6_ROJO;
            break;
        case ESTADO2:
            // Calle A (horizontal) rojo, Calle B (vertical) verde
            LPC_GPIO1->FIOSET = (1<<18|1<<23); //S1_ROJO|S2_ROJO|S3_VERDE|S4_VERDE
            // Peatones S5 y S6 en rojo
            LPC_GPIO0->FIOSET = (1<<16|1<<19);//S5_ROJO | S6_ROJO
            break;
        case ESTADO2b:
            // Calle A rojo, Calle B verde
            LPC_GPIO1->FIOSET = (1<<18|1<<23);//S1_ROJO | S2_ROJO | S3_VERDE | S4_VERDE
            // Peatones S5 verde y amarillo parpadeante y S6 en rojo
            LPC_GPIO0->FIOSET = (1<<17|1<<18|1<<19);//S5_VERDE | S5_AMARILLO | S6_ROJO
            break;
        case ESTADO3:
            // Calle A rojo, Calle B amarillo
            LPC_GPIO1->FIOSET = (1<<18|1<<22); //S1_ROJO|S2_ROJO|S3_AMARILLO|S4_AMARILLO
            // Peatones S5 y S6 en rojo
            LPC_GPIO0->FIOSET = (1<<16|1<<19);// S5_ROJO | S6_ROJO
            break;
    }
}
// Presentar en Display
// **************************************************
void PresentarenDisplay(void){
    // Actualizar tiempo restante del Estado y digitos pAra presentacion
    if (duracion > 0) {
        duracion-=1;
    }
    segundos[2]= duracion/10000;           //Decenas de segundos
    segundos[1]=(duracion%10000)/1000;     //Segundos
    segundos[0]=(duracion%10000)%1000/100; //Decimas de segundo
    // Cambiar indice para multiplexacion y dato a presentar
    indice++;
    if (indice>5) indice=0;
    LPC_GPIO0->FIOCLR = (0X3F<<4);        // Apagar los 6 anodos
    LPC_GPIO2->FIOSET= (0X0FF);           // Apagar los segmentos
    LPC_GPIO0->FIOSET = (1<<(indice+4));  //Enciender el que corresponde
    switch (indice){
        case 5:
            LPC_GPIO2->FIOCLR= (~E);
            break;
        case 4:
            if(estadoActual==ESTADO0b)
                LPC_GPIO2->FIOCLR= (~(BCDto7seg[0]));
            else if(estadoActual==ESTADO2b)
                LPC_GPIO2->FIOCLR= (~(BCDto7seg[2]));
            else
                LPC_GPIO2->FIOCLR= (~(BCDto7seg[estadoActual]));
            break;
        case 3:
            if(estadoActual==ESTADO0b||(estadoActual==ESTADO2b))
                LPC_GPIO2->FIOCLR= (~O);
            else
                LPC_GPIO2->FIOCLR= (~Menos);
            break;
        case 2: case 1: case 0:
            if(segundos[indice] < 10)
                LPC_GPIO2->FIOCLR= (~(BCDto7seg[segundos[indice]]));
            break;
        default: {break;}
    }
}
// Manejo de Parpadeos
// **************************************************
void ManejodeParpadeos(void){
    switch (estadoActual){
        case ESTADO0b:
            parpadeoFlag +=1;  // Incremento de 1 ms
            inicioParpadeoPeaton+=1;
            if(parpadeoFlag>= TIEMPO_PARPADEO_AMARILLO){
                parpadeoFlag=0;
                LPC_GPIO0->FIOPIN^=(1<<20); //S5_AMARILLO^=1  (P0.20)
                if 	(inicioParpadeoPeaton>=TIEMPO_INICIO_PARPADEO_PEATON)
                {
                    LPC_GPIO0->FIOPIN ^= (1<<21);
                }
            }
                    break;
        case ESTADO2b:
            parpadeoFlag +=1;  //Incremento de 1 ms
            inicioParpadeoPeaton+=1;
            if(parpadeoFlag>= TIEMPO_PARPADEO_AMARILLO){
                parpadeoFlag=0;
                LPC_GPIO0->FIOPIN ^= (1<<17);//S5_AMARILLO^=1  (P0.17)
                if 	(inicioParpadeoPeaton>=TIEMPO_INICIO_PARPADEO_PEATON)
                {
                    LPC_GPIO0->FIOPIN ^= (1<<18);//S5_AMARILLO^=1  (P0.18)
                }
            }
                    break;
        default: {break;}
    }
}