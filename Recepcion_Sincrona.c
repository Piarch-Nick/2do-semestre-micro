#include <Recepcion_Sincrona.h>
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





// Variables Globales //
///////////////////////////////////////////////////////
int n_bits =0;
int1 bit_rx=0;
int1 comienzo=0;
int32 buffer_rx = 0;
int dato_1 = 0;
int dato_2 = 0;
int dato_3 = 0;
int dato_4 = 0;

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
                  
/////////////////////////////////////////////////////////



                    
void main()
{

                output_bit(tx,1);   // lo dejamos inactivo, es decir, en 1
              
                delay_ms(10);
                
                
        while(true)
        {
             ///////Verificamos flanco del clk////////////////
             
                   if(input(clk)==1)
                   {
                        while(input(clk) == 1) // mientras clk esta en alto no hagas nada
                           {;}
                           if (input(rx) == 0)  // si en el flanco de bajada del clk, rx es 1 sigue buscando...
                           {
                              comienzo = 0;
                           }
                           else if (input(rx) == 0) // si en el flanco de bajada del clk, rx es 0 empezamos la comunicacion 
                           {
                              comienzo = 1;
                           }
                   }
                   
           //////////////Preguntamos si llego un dato///////////////////////
           
                  n_bits = 0;  //limpia el conteo
             
                  if(comienzo == 1)
                  {
                      delay_us(700);  // delay para pasar al positivo del clk
                      for (int k=0 ; k<32 ; k++)      
                      {
                       
                        while(input(clk) == 1) // mientras clk esta en alto no hagas nada
                           {;}    
                       
                              bit_rx = input(rx);    // en el flanco de bajada de clk lee 
                           
                              if(bit_rx == 1)
                              {
                                     buffer_rx = buffer_rx >> 1;           // desplazamos el byte
                                     buffer_rx = (buffer_rx & 0b01111111); // limpiar el bit MSB
                                     buffer_rx = (buffer_rx | 0b10000000); // colocar "1" en el bit MSB
                              }
                              else
                              {
                                     buffer_rx = buffer_rx >> 1;           // desplazamos el byte
                                     buffer_rx = (buffer_rx & 0b01111111); // limpiar el bit MSB   
                              }
                         //      n_bits = k+1;
                               delay_us(700);
                        }
                      ////////////Luego de recibir 32 bits////////////////////////
                      dato_1 = buffer_rx[1];
                      dato_2 = buffer_rx;
                      dato_3 = buffer_rx;
                      dato_4 = buffer_rx;
                      }
                      
          
                  }
           
           
                      
}
                  /*
      
               //            output_bit(tx,0);  
                           /////////////////////LEER EL "OK"///////////
                           //////////////////////////////////////////////
                        for (int k=0 ; k<8 ; k++)       /// llega justo al 10mo flanco, luego de 9 flancos de subida
                      {
                      
                        while(flanco_subida == 0)
                           {;}
                        if(flanco_subida == 1 && n_bits == k)
                        {
                           bit_rx = input(rx);
                              if(bit_rx == 1)
                              {
                                     buffer_rx = buffer_rx >> 1;           // desplazamos el byte
                                     buffer_rx = (buffer_rx & 0b01111111); // limpiar el bit MSB
                                     buffer_rx = (buffer_rx | 0b10000000); // colocar "1" en el bit MSB
                                     n_bits = k+1;
                                     delay_us(550);
                              }
                              else
                              {
                                     buffer_rx = buffer_rx >> 1;           // desplazamos el byte
                                     buffer_rx = (buffer_rx & 0b01111111); // limpiar el bit MSB
                                     n_bits = k+1;
                                     delay_us(550);
                              }                       
                        }
                      }
                      
                         n_bits = 0;  //limpia el conteo
                          // if(buffer_rx == 0b00000101)// recivo el ok
                             if(buffer_rx == 0b11111111)
                             {
                                 ok=1;
                             }
                             else
                             {
                                 error = 1; 
                             }
                      ////////////////////////////////////////////////////////////////////////////////////
                      ////////////////////////////////////////////////////////////////////////////////
                  break;
                  
   while(TRUE)
   {


   }

}
*/
