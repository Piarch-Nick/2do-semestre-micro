#include <Comunicacion_Sincrona.h>
#include <math.h>
//// configuraciones ////
#fuses nowdt    //desactiva perro guardian. es un temporizador que reinicia el microcontrolador si detecta que el programa se ha quedado atascado en un bucle infinito
#fuses HSH         // para configurar el pic a frecuencias de clk mas de 8M Hz. 
#fuses noprotect  //permite que el código almacenado en el microcontrolador pueda ser leído por dispositivos externos, lo cual puede ser útil durante el desarrollo y la depuración, pero no es recomendable para productos finales donde se desea proteger la propiedad intelectual.
//#fuses nomclr     //El fusible NOMCLR desactiva la función de Master Clear (MCLR) del microcontrolador. Cuando NOMCLR está activado, el pin MCLR se convierte en una entrada digital normal en lugar de ser utilizado para reiniciar el microcontrolador1. Esto puede ser útil si necesitas más pines de entrada/salida y no necesitas la función de reinicio externo.
//#fuses novregen   // se utiliza para desactivar la función de Voltage Regulator Enable (VREGEN) en algunos microcontroladores PIC. Esta función controla el regulador de voltaje interno del microcontrolador.. Al usar #FUSES NOVREGEN, se desactiva esta función, lo que puede ser útil en situaciones donde se utiliza una fuente de alimentación externa regulada o cuando se desea reducir el consumo de energía
//////////////////////////

// Manejo de Puertos ///
////////////////////////////////
#use standard_io(a)
#use standard_io(b)
#use standard_io(c)
#use standard_io(d)



#define tx   PIN_C0
#define rx   PIN_C1
#define clk   PIN_C2
#define led_0   PIN_D0
#define led_1   PIN_D1
#define led_2   PIN_D2
#define led_3   PIN_D3
#define led_4   PIN_D4
#define led_5   PIN_D5
#define led_6   PIN_D6
#define led_7   PIN_D7


// --- Prototipos de Funciones ---
void iniciar_comunicacion_sincrona();
void finalizar_comunicacion_sincrona();
void transmitir_byte_sincrono(unsigned char dato);
//unsigned char recibir_byte_sincrono(); // Prototipo para la función de recepción (no implementada en este ejemplo)



                     //h   //o   //l   //a
int matriz[6][4] = {{0x68, 0x6F, 0x6C, 0x61}, 
                     //z   //a   //h   //i
                    {0x7A, 0X61, 0X68, 0x69},
                    //z   //a   //h   //i
                    {0x7A, 0X61, 0X68, 0x69},
                    //z   //a   //h   //i
                    {0x7A, 0X61, 0X68, 0x69},
                    //z   //a   //h   //i
                    {0x7A, 0X61, 0X68, 0x69}, 
                    //z   //a   //h   //i
                    {0x7A, 0X61, 0X68, 0x69}};


// Variables Globales //
////////////////////////
int1 flanco_subida = 1;
int n_bits =0;
int1 bit_envio=0;
int fila;
int columna;
////////////////////////


#INT_TIMER0                             /// genera la senal CLK
void interrupt()   // cada 0.5ms entra
{
      if(flanco_subida == 0)
      {
            output_bit(clk,1);
            flanco_subida=1;
      }
      else
      {
            output_bit(clk,0);
            flanco_subida=0;
      }
    set_timer0(100);
}


void main()
{
   setup_timer_0(RTCC_INTERNAL | RTCC_8_BIT | RTCC_DIV_16);
   set_timer0(100);                  // desborda en 500us        // cada tic es de 3.2us
                                       
// Configurar los pines como salida inicialmente
   output_low(clk); // Asegurar que el reloj esté bajo
   output_high(tx); // Asegurar que los datos estén en alto
   delay_ms(100); // Esperar 100ms segundo antes de la próxima transmisión
   enable_interrupts(GLOBAL);
   enable_interrupts(INT_TIMER0);
   fila=0;
   columna=0;
                 
//!   //MANDAR COMANDO "READY"
//!              /////////////////////////////////////////////////////////////////////
//!                      enable_interrupts(GLOBAL);
//!                      enable_interrupts(INT_TIMER0);
//!                      for (int k=0 ; k<8 ; k++)
//!                      {
//!                         while(flanco_subida == 1)
//!                           {;}
//!                        if(flanco_subida == 0 && n_bits == k)
//!                        {
//!                           bit_envio = comando[12]>>k & 0b00000001 ;   //Enviamos los 8 bits de ready
//!                           output_bit(tx,bit_envio);                   //0b00011011
//!                           n_bits = k+1;
//!                           delay_us(600);
//!                        }
//!                        else 
//!                        {
//!                          ;
//!                        }  
//!                      }
//!                      output_bit(tx,0);
//!                      n_bits = 0;  //limpia el conteo

   while(TRUE) {
   
      iniciar_comunicacion_sincrona();
      
       while(flanco_subida == 0)  // miestras clk en bajo no hacer nada
             {;}
            
             output_low(tx);        // bit de inicio en el flanco de subida
             
      while(flanco_subida == 1)  // miestras clk en alto no hacer nada
             {;}
         
             n_bits = 0;
      
      for(columna=0 ; columna<4 ; columna++)
      {
            
         transmitir_byte_sincrono(0x55); 
       //  columna++;
         //delay_us(10); // Esperar 100ms segundo antes de la próxima transmisión
      }
      fila = 0;
      columna = 0;
      finalizar_comunicacion_sincrona();
      delay_ms(100);
      // Aquí podrías llamar a recibir_byte_sincrono() si quisieras recibir datos
   }
}

// --- Implementación de Funciones ---

// Inicia la comunicación (opcional, para indicar el comienzo de una trama)
void iniciar_comunicacion_sincrona() 
{
   // output_low(clk); // Reloj bajo
    output_high(tx); // Datos bajos (o lo que el protocolo requiera como inicio)
    delay_us(10);        // Pequeño retardo
}

// Finaliza la comunicación (opcional, para indicar el fin de una trama)
void finalizar_comunicacion_sincrona() 
{
    //output_low(clk); // Reloj bajo
    output_high(tx); // Datos bajos (o lo que el protocolo requiera como fin)
    delay_us(10);        // Pequeño retardo
}

//Función para transmitir un byte de forma síncrona (como maestro)
// Transmite el bit más significativo (MSB) primero.
void transmitir_byte_sincrono(unsigned char dato) 
{

    for (int k=0 ; k<8 ; k++)
                      {
                        while(flanco_subida == 0)  // miestras clk en bajo no hacer nada
                          {;}
                          
                        if(flanco_subida == 1 && n_bits == k)
                        {
                           bit_envio = matriz[fila][columna]>>k & 0b00000001;   //Enviamos los 8 bits de ready
                           output_bit(tx,bit_envio);                   //0b00011011
                           n_bits = k+1;
                      //     columna++;
                           delay_us(600);
                        }
                        else 
                        {;}  
                      }
                       while(flanco_subida == 0)  // miestras clk en bajo no hacer nada
                          {;}
                         
                      n_bits = 0;  //limpia el conteo
                      fila = 0;
}

// Prototipo de función para recibir un byte de forma síncrona (como maestro)
// Para implementar esto, necesitarías configurar SDA_PIN como entrada y leer
// su estado en el flanco de reloj apropiado.
/*
unsigned char recibir_byte_sincrono() {
    unsigned char dato_recibido = 0;
    unsigned char i;

    // Asegurarse de que SDA_PIN sea entrada
    set_tris_b(set_tris_b() | (1 << 1)); // Configura PIN_B1 como entrada (bit 1 del Puerto B)

    for (i = 0; i < 8; i++) {
        output_high(SCK_PIN); // Generar flanco ascendente del reloj
        delay_us(10);         // Esperar a que el esclavo ponga el dato

        // Leer el bit en el flanco de reloj
        if (input(SDA_PIN)) {
            dato_recibido |= (0x80 >> i); // Almacenar el bit recibido (MSB primero)
        }

        output_low(SCK_PIN); // Generar flanco descendente del reloj
        delay_us(10);

        // Opcional: Pequeño retardo adicional si es necesario
    }
    // Volver a configurar SDA_PIN como salida si es necesario para futuras transmisiones
    set_tris_b(set_tris_b() & ~(1 << 1)); // Configura PIN_B1 como salida

    return dato_recibido;
}
   }

}
*/
