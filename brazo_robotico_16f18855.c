#include <brazo_robotico_16f18855.h>
#fuses nowdt    //desactiva perro guardian. es un temporizador que reinicia el microcontrolador si detecta que el programa se ha quedado atascado en un bucle infinito
#fuses hs         // para configurar el pic a frecuencias de clk mas de 8M Hz. 
#fuses noprotect  //permite que el código almacenado en el microcontrolador pueda ser leído por dispositivos externos, lo cual puede ser útil durante el desarrollo y la depuración, pero no es recomendable para productos finales donde se desea proteger la propiedad intelectual.
//#fuses nomclr     //El fusible NOMCLR desactiva la función de Master Clear (MCLR) del microcontrolador. Cuando NOMCLR está activado, el pin MCLR se convierte en una entrada digital normal en lugar de ser utilizado para reiniciar el microcontrolador1. Esto puede ser útil si necesitas más pines de entrada/salida y no necesitas la función de reinicio externo.
//#fuses novregen   // se utiliza para desactivar la función de Voltage Regulator Enable (VREGEN) en algunos microcontroladores PIC. Esta función controla el regulador de voltaje interno del microcontrolador.. Al usar #FUSES NOVREGEN, se desactiva esta función, lo que puede ser útil en situaciones donde se utiliza una fuente de alimentación externa regulada o cuando se desea reducir el consumo de energía
#use standard_io(a)
#use standard_io(b)
#use standard_io(c)
//#use delay(clock = 20Mhz)

int16 adc;
int16 adc_escalado;
int16 posicion;
int  reg_b;
int16 time;
int estado_actual;
int16 reg_memory;
short aviso;

void initial ()
{
adc=0;
aviso=0;
adc_escalado=0;
posicion=0;
reg_memory=0;
reg_b = 0b11000000;
time=20;
output_b(0x00);
estado_actual=0;
}


void elegir_estado_actual()
{
   if (estado_actual == 0 && input(pin_a1) == 1)
      {
         estado_actual = 1; // estado de mover el motor arbitrariamente...
         delay_ms(10);
      }
   else if (estado_actual == 1 && input(pin_a1) == 0)
      {
         estado_actual = 2; // estado de memorizar posicion y regrezar a la posicion inicial....
      }
   else if (estado_actual == 2 && aviso == 1)
      {
         estado_actual = 3;  //estado para moverse automaticamente segun la memorizacion...    
      }
   else 
        estado_actual = estado_actual;
}


void ejecutar_estado_actual()
{
   switch (estado_actual)
      {
         case 0:   //estado de prueba de leds...
                
                                 output_b (0b00001110);
                                 delay_ms(500);
                                 output_b (0b00000000);
                                 delay_ms(500);
                                 break;
       
         case 1:  // estado de mover arbitrariamente...
                        
                                 setup_adc(adc_clock_internal);
                                 setup_adc_ports(sAN0);
                                 set_adc_channel(0);
                                 delay_us(100);
                                 adc = read_adc();
                                 adc_escalado = adc*2;    // como el motor es de 2048 pasos cada vuelta, escalamos los 1023 binarios a 2048 posiciones enteras...!!
                                       
                                 if (posicion == adc_escalado +1 || posicion == adc_escalado -1 || posicion == adc_escalado -2 || posicion == adc_escalado +2 || posicion == adc_escalado -3 || posicion == adc_escalado +3 || posicion == adc_escalado -4 || posicion == adc_escalado +4) // si la posicion a lazo abierto es similar a la posicion del potenciometro todo se queda quieto..!!
                                       {
                                  
                                       }
                                 else if (posicion < adc_escalado)  // si la posicion del potenciometro es mayor a la posicion del motor a lazo abierto, haz que mueva a un lado... 
                                       {
                                           if (reg_b == 0b11000000)////  1100 1001 0011 0110
                                             {
                                                reg_b = 0b10010000;
                                                posicion = posicion + 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                           else if (reg_b == 0b10010000)////  1100 1001 0011 0110
                                             {
                                                reg_b = 0b00110000;
                                                posicion = posicion + 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                           else
                                             {
                                                reg_b = reg_b << 1;         // aunque cambie el argumento del output_b() este no cambia por el lach. a menos que se llame.
                                                posicion = posicion + 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                       }
                                    
                                   else if (posicion > adc_escalado) // si la posicion del potenciometro es menor a la posicion del motor a lazo abierto, haz que mueva al otro lado... 
                                     {   
                                          if (reg_b == 0b00110000)
                                             {
                                                reg_b = 0b10010000;
                                                posicion = posicion - 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                          else if (reg_b == 0b10010000)
                                             {
                                                reg_b = 0b11000000;
                                                posicion = posicion - 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                          else
                                             {
                                                reg_b = reg_b >> 1;         // aunque cambie el argumento del output_b() este no cambia por el lach. a menos que se llame.
                                                posicion = posicion - 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }      
                                    }
      
                  break;
                  
         case 2:  // estado de memorizar e inicializar posicion....
                                reg_memory = posicion;
                                          for (int w = posicion ; w > 0 ; w=w-1)
                                          {
                                                if (reg_b == 0b00010000)
                                                   {
                                                      reg_b = 0b10000000;
                                                      output_b (reg_b);
                                                      delay_ms(time);
                                                   }
                                                else
                                                   {
                                                      reg_b = reg_b >> 1;       
                                                      output_b (reg_b);
                                                      delay_ms(time);
                                                   }
                                          }
                                aviso=1;
                                posicion=0;  // a pesar de cambiar el valor, el reg_memory ya ha almacenado el valor anterior por un lach, asi que no cambia el valor almacenado en reg_memory...!!
        
                  break;
         case 3:  // estado de automatismo.....
         while(true)
         {
                                   for (int w = 0 ; w < reg_memory ; w++)
                                          {
                                                if (reg_b == 0b10000000)
                                             {
                                                reg_b = 0b00010000;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                           else
                                             {
                                                reg_b = reg_b << 1;         // aunque cambie el argumento del output_b() este no cambia por el lach. a menos que se llame.
                                                posicion = posicion + 1;
                                                output_b (reg_b);
                                                delay_ms(time);
                                             }
                                          }
                                           for (int w = reg_memory ; w > 0 ; w=w-1)
                                          {
                                                if (reg_b == 0b00010000)
                                                   {
                                                      reg_b = 0b10000000;
                                                      output_b (reg_b);
                                                      delay_ms(time);
                                                   }
                                                else
                                                   {
                                                      reg_b = reg_b >> 1;       
                                                      output_b (reg_b);
                                                      delay_ms(time);
                                                   }
                                          }
         }
                  break;
      }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////  PRINCIPAL   ////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void main()
{

   initial();      // inicializar variables

   while(true)
   {
      elegir_estado_actual();    // maquina de mealy que, en funcion del estado actual y de las entradas decide cual es su estado futuro...
      ejecutar_estado_actual();  // ejecuta el estado correspodiente..
   }
}
