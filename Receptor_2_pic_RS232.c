#include <Receptor_2_pic_RS232.h>

//// configuraciones ////
#fuses nowdt    //desactiva perro guardian. es un temporizador que reinicia el microcontrolador si detecta que el programa se ha quedado atascado en un bucle infinito
#fuses hs         // para configurar el pic a frecuencias de clk mas de 8M Hz. 
#fuses noprotect  //permite que el código almacenado en el microcontrolador pueda ser leído por dispositivos externos, lo cual puede ser útil durante el desarrollo y la depuración, pero no es recomendable para productos finales donde se desea proteger la propiedad intelectual.
//#fuses nomclr     //El fusible NOMCLR desactiva la función de Master Clear (MCLR) del microcontrolador. Cuando NOMCLR está activado, el pin MCLR se convierte en una entrada digital normal en lugar de ser utilizado para reiniciar el microcontrolador1. Esto puede ser útil si necesitas más pines de entrada/salida y no necesitas la función de reinicio externo.
//#fuses novregen   // se utiliza para desactivar la función de Voltage Regulator Enable (VREGEN) en algunos microcontroladores PIC. Esta función controla el regulador de voltaje interno del microcontrolador.. Al usar #FUSES NOVREGEN, se desactiva esta función, lo que puede ser útil en situaciones donde se utiliza una fuente de alimentación externa regulada o cuando se desea reducir el consumo de energía
////

#use standard_io(a)
#use standard_io(b)
#use standard_io(c)

#define led_0        pin_b7
#define led_1        pin_b6
#define led_2        pin_b5
#define led_3        pin_b4



char dato = 0;
char buffer_rx [20];  // 3 cifras el entero, el punto, dos decimales y el '\n'
int i_buffer=0;
int1 aviso=0;
char inicia[7] = "inicia";
char contro[7] = "contro";
char stop[5] = "stop";
char duty_inicial[5] = "duty";
char duty_30[3] = "30";
char duty_40[3] = "40";
char duty_50[3] = "50";
int flag_int = 0;

#INT_RDA
void  RDA_isr(void) 
{
 i_buffer = 0;  // posicion 0 del buffer
  
  do
  {
         buffer_rx[i_buffer] = getch(PORT1);   // espera haata que halla un caracter disponible y guarda en el buffer
         i_buffer++;                           // incrementa la posicion del buffer
  
  
  } while(buffer_rx[i_buffer-1] != '\n'   &&   buffer_rx[i_buffer-1] != '\r');  // si encuentra algun salto de linea o retorno de carro guardado en la utima casilla leida se sale
  
  buffer_rx[i_buffer-1] = '\0';  // sustituye el '\r' o '\n' por el caracter nulo '\0' que coloca todas las demas casillas siguientes del buffer en cero y no las lee.
  flag_int = 1;   //         indicar que se ha leido por una interrupcion.
}

void main()
{

   enable_interrupts(INT_RDA);
   enable_interrupts(GLOBAL);
   delay_ms(1500);

   while(TRUE)
   {
         if(flag_int == 0)
         {
               output_toggle(led_0);
               output_low(led_1);
               output_low(led_2);
               output_low(led_3);
               delay_ms(500);
         }
         else 
         {
               if (buffer_rx[0] == 'a')
               {
                  output_high(led_1);
                  delay_ms(1000);
                  output_low(led_1);
                  output_low(led_2);
                  output_low(led_3);
                  flag_int = 0;
               }
               
               else if (buffer_rx[0] == 'b')
               {
                  output_high(led_2);
                  delay_ms(1000);
                  output_low(led_1);
                  output_low(led_2);
                  output_low(led_3);
                  flag_int = 0;
               }
               
               else if (buffer_rx[0] == 'c')
               {
                  output_high(led_3);
                  delay_ms(1000);
                  output_low(led_1);
                  output_low(led_2);
                  output_low(led_3);
                  flag_int = 0;
               }
         }
   }

}
