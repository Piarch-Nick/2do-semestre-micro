#include <MODIF.h>
#include <string.h>
#include <stdlib.h>  // atoi()
#include <stdio.h>


//// configuraciones ////
#fuses nowdt    //desactiva perro guardian. es un temporizador que reinicia el microcontrolador si detecta que el programa se ha quedado atascado en un bucle infinito
#fuses HS         // para configurar el pic a frecuencias de clk mas de 8M Hz. 
#fuses noprotect  //permite que el código almacenado en el microcontrolador pueda ser leído por dispositivos externos, lo cual puede ser útil durante el desarrollo y la depuración, pero no es recomendable para productos finales donde se desea proteger la propiedad intelectual.
//#fuses nomclr     //El fusible NOMCLR desactiva la función de Master Clear (MCLR) del microcontrolador. Cuando NOMCLR está activado, el pin MCLR se convierte en una entrada digital normal en lugar de ser utilizado para reiniciar el microcontrolador1. Esto puede ser útil si necesitas más pines de entrada/salida y no necesitas la función de reinicio externo.
//#fuses novregen   // se utiliza para desactivar la función de Voltage Regulator Enable (VREGEN) en algunos microcontroladores PIC. Esta función controla el regulador de voltaje interno del microcontrolador.. Al usar #FUSES NOVREGEN, se desactiva esta función, lo que puede ser útil en situaciones donde se utiliza una fuente de alimentación externa regulada o cuando se desea reducir el consumo de energía
//////////////////////////


#use rs232(baud=57600,parity=N,xmit=PIN_C6,rcv=PIN_C7,bits=8,stream=PORT1)



// Manejo de Puertos ///
////////////////////////////////
#use standard_io(a)
#use standard_io(b)
#use standard_io(c)
#use standard_io(d)
#use standard_io(e)
/////////////////////////

#define servo_Ma            PIN_D7
#define EV                  PIN_C1
#define servo_MT            PIN_C2
#define paro_emerg          PIN_D0
#define dosificandoA        PIN_D1
#define dosificandoB        PIN_D2
#define mezclando           PIN_D3
#define control_calidad     PIN_D4
#define dispensando         PIN_D5



//// Prototipos de Funciones 
//void initial ();
//void elegir_estado_actual();
//void ejecutar_estado_actual();
void MOVER_STEPP_MOTOR_1();
void MOVER_STEPP_MOTOR_2();
void RECEPCION_PARCIAL();
void Alerta();
void PE();
//////////////////////////////////




// Variables Globales //
///////////////////////////////////////////////////////
int16 adc = 0;
float nivel_1 = 0;
float nivel_2 = 0;
int umbral_nivel_critico = 10;  // 10% del nivel (10cm)
int1 flag_alerta_nivel = 0;
FLOAT volumen_total_mezclar = 100;   // 100ml    // maximo hasta 200ml
int proporcion_tanque_A = 70;      //70%  70ml  
int proporcion_tanque_B;
float volumen_A_mezclar;
float volumen_B_mezclar;
int16 numero_de_pasos_stepp_1;
int16 numero_de_pasos_stepp_2;
int reg_desplazamiento1 = 0b00000011;  // comenzar a mover el stepp_motor1
int reg_desplazamiento2 = 0b00110000;  // comenzar a mover el stepp_motor2
int count1=0;
int duty_servo_MT = 0;
int duty_servo_Ma = 0;
int1 vibracion_alta = 0;
int16 calidad;
int1 flag_comando=0;
float ciclos = 0;

int flag_int = 0;
char buffer_rx [15];  //
char comando [7];
char parametro_1 [5];
char parametro_2 [5];
int16 a;
int16 b;
int16 c;
int i_buffer = 0;
int1 iniciar=0;
int calidad_minima = 20;
int calidad_maxima = 40;
int1 buena_calidad=0;
int1 paro=0;
int1 alertaa=0;
int1 PAR = 0;
int16 tiempo_servo=5;                                                          //M
int16 tiempo_dispensar=4000;                                                    //M
int time_stepp = 15; //se garantiza velocidad normal para los paso a paso.
int1 morir=0;
/////comando/////
char NIV[4] = "NIV";
char REC[4] = "REC";
char DOS[4] = "DOS";
char AGI[4] = "AGI";
char TUR[4] = "TUR";
char DIS[4] = "DIS";
char PAR_E[6] = "PAR_E";
char REA_OE[7] = "REA_OE";
char ReM[4] = "ReM";
char Desc[5] = "Desc";
/////////////////////////////////////////////////////////





#INT_TIMER0
void interrupt()       // cada 100us entra
{

      if(count1 == 200)      //perido 20ms  //frecuencia 50hz
      {
            output_bit(servo_Ma,1); 
            output_bit(servo_MT,1); 
            count1=0;
      }
      
      else if (count1 < 200)
      {
           if(count1 == duty_servo_Ma) 
           {
             output_bit(servo_Ma,0);
           }
           if(count1 == duty_servo_MT) 
           {
             output_bit(servo_MT,0);
           }
              count1++;
      }
      //set_timer0(6);
      set_timer0(30); // colocamos esta carga quiza para cuadrar los retardos
      
}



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
 
if(strcmp(buffer_rx, PAR_E)==0)
   {PAR=1;}

}



  
                    
void main()
{
       setup_timer_0(RTCC_INTERNAL | RTCC_8_BIT |RTCC_DIV_2);
       set_timer0(6);                  // desborda en 100us // cada tic es de 400ns
                                   
       disable_interrupts(GLOBAL);
       disable_interrupts(INT_TIMER0);

       enable_interrupts(INT_RDA);
       enable_interrupts(GLOBAL);
       setup_adc(ADC_CLOCK_INTERNAL);
       setup_adc_ports(AN0_TO_AN4);
       
       duty_servo_MT = 3;    // 300us ===> 0 grados
       
                
                
        while(true)
        {
           
          
         // Decir al usuario que suministre cualquier comando (se sale al colocal DOS)
         
                        while(iniciar == 0)
                        {
                         output_low(dispensando);         // M
                          output_low(control_calidad);         // M
                            memset(buffer_rx, 0, 15);                           // M
                            memset(comando, 0, 7);                           // M
                            memset(parametro_1, 0, 5);                           // M
                            memset(parametro_2, 0, 5);                           // M

                            flag_int = 0;  // borramos el aviso de recepcion de datos.
                            printf("Vamos a Inicializar el Sistema. \r\n");
                            printf("Suministre el Parametro del Comando NIV. \r\n");
                            while(flag_int == 0)
                            {
                                  // se queda esperando hasta que llegue una trama de recepcion de datos por INT_RDA 
                            }    
                        
                      //     PE();  
                        RECEPCION_PARCIAL();  /// Funcion que separa comando(NIV) Parametro_1 (10) y parametro_2 (0) antes y despues de la coma (,)
                        
                        if (strcmp(comando, DOS) == 0)
                        {iniciar = 1;}
                           
                        printf("Los valores almacenados son los siguientes: \r\n");
                 //       printf("comando: %s\r\n", comando);                     //M
                        delay_ms(1000);
                        
               
                        if (strcmp(comando, NIV) == 0) // si el comando es NIV se asigna el de nivel critico de agua
                        {umbral_nivel_critico=b;
                        printf("comando: %s\r\n", comando);
                        delay_ms(500);
                        printf("umbral_nivel_critico: %Lu\r\n", b);
                        delay_ms(500);
                        }            
                   else if(strcmp(comando, REC) == 0)  // si el comando es REC se asigna el de VOLUMEN Y PROPORCION de agua
                        {proporcion_tanque_A=c;
                         volumen_total_mezclar=b;
                         printf("comando: %s\r\n", comando);
                        delay_ms(500);
                        printf("volumen_total_mezclar: %Lu\r\n", b);
                        delay_ms(500);
                         printf("proporcion_tanque_A: %Lu\r\n", c);
                        delay_ms(500);
                         } 
                   else if(strcmp(comando, AGI) == 0)  // si el comando es REC se asigna el de VOLUMEN Y PROPORCION de agua
                        {vibracion_alta=b;
                         tiempo_servo=c;
                         printf("comando: %s\r\n", comando);
                        delay_ms(500);
                        printf("vibracion_alta: %Lu\r\n", b);
                        delay_ms(500);
                         printf("tiempo_servo: %Lu\r\n", c);
                        delay_ms(500);
                         }
                   else if(strcmp(comando, TUR) == 0)  // si el comando es REC se asigna el de VOLUMEN Y PROPORCION de agua
                        {calidad_minima=b;
                         calidad_maxima=c;
                         printf("comando: %s\r\n", comando);
                        delay_ms(500);
                        printf("calidad_minima: %Lu\r\n", b);
                        delay_ms(500);
                         printf("calidad_maxima: %Lu\r\n", c);
                        delay_ms(500);
                         }
                  else if(strcmp(comando, DIS) == 0)  // si el comando es REC se asigna el de VOLUMEN Y PROPORCION de agua
                        {tiempo_dispensar=b;
                         printf("comando: %s\r\n", comando);
                        delay_ms(500);
                        printf("tiempo_dispensar: %Lu\r\n", b);
                        delay_ms(500);
                        }
                
                         
                  
   
        
         
                        }
                        
                        
                        memset(buffer_rx, 0, 15);                           // M
                        flag_int = 0;  // borramos el aviso de recepcion de datos.
                        
                        
                        
         // Leer el nivel de los tanques A y B
                                 set_adc_channel(0);               //potenciometro del motor1
                                 delay_us(100);
                                 adc = read_adc(ADC_START_AND_READ);   // nivel 0-5v....0-1023.....0-100cm
                                 nivel_1 = ((adc*100)/1023);           // nivel_1 en cm     
                                 printf("nivel_1: %f \r\n", nivel_1);          //M
            
                                 set_adc_channel(1);               //potenciometro del motor1
                                 delay_us(100);
                                 adc = read_adc(ADC_START_AND_READ);   // nivel 0-5v....0-1023.....0-100cm
                                 nivel_2 = ((adc*100)/1023);           // nivel_1 en cm 
                                 printf("nivel_2: %f \r\n", nivel_2);          //M
                                 
                                 PE();
         
         
         // Alertar si los niveles estan en el nivel critico
                                 if (nivel_1 <= umbral_nivel_critico) // si nivel_1 es menor umbral de nivel critico
                                 {
                                      Alerta();
                                 }
                                 if (nivel_2 <= umbral_nivel_critico) // si nivel_1 es menor umbral de nivel critico
                                 {
                                      Alerta();
                                 }
                                 
         
         if(morir==0)
         {
         // Calcular los pasos de los stepp motors
                                 proporcion_tanque_B = 100 - proporcion_tanque_A;   // 100% - 70% = 30%
                                 volumen_A_mezclar = (volumen_total_mezclar * proporcion_tanque_A)/100.;  //(100ml*70%)/100 = 70ml
                                 volumen_B_mezclar = (volumen_total_mezclar * proporcion_tanque_B)/100.;  //(100ml*30%)/100 = 30ml
                                 numero_de_pasos_stepp_1 = (volumen_A_mezclar*1000.)/50.;   // 70ml*1000/50= 1400 pasos
                                 numero_de_pasos_stepp_2 = (volumen_B_mezclar*1000.)/30.;   // 30ml*1000/30= 1000 pasos   
             printf("numero_de_pasos_stepp_1: %Lu\r\n",numero_de_pasos_stepp_1);
             printf("numero_de_pasos_stepp_2: %Lu\r\n",numero_de_pasos_stepp_2);     
             
             printf("proporcion_tanque_A: %u\r\n",proporcion_tanque_A);
             printf("proporcion_tanque_B: %u\r\n",proporcion_tanque_B); 
             printf("volumen_A_mezclar: %f\r\n",volumen_A_mezclar);   /// FLOAT
             printf("volumen_B_mezclar: %f\r\n",volumen_B_mezclar);  
                                
         // Mover los stepp motor al numero de pasos adecuados 
                                 output_high(dosificandoA);
                                 printf("dosificandoA.\r\n");
                                 output_low(dosificandoB);
                                 output_low(mezclando);
                                 output_low(control_calidad);
                                 output_low(dispensando);
                                 
                                 
                                 
                                 MOVER_STEPP_MOTOR_1();    // da como 1400 pasos c/u 15ms. Todo aprox 21 segundos
                                
                                 output_low(dosificandoA);
                                 printf("dosificandoB.\r\n");
                                 output_high(dosificandoB);
                                 output_low(mezclando);
                                 output_low(control_calidad);
                                 output_low(dispensando);
                                 MOVER_STEPP_MOTOR_2();    // da como 1000 pasos c/u 15ms. Todo aprox 15 segundos
                                 PE();

         
         
         // Se activa la vibracion con servomotor Ma
                                enable_interrupts(GLOBAL);
                                enable_interrupts(INT_TIMER0);
                                set_timer0(30); // colocamos esta carga quiza para cuadrar los retardos
                                
                                ciclos = (tiempo_servo/0.6);
                                
                                output_low(dosificandoA);
                                 printf("mezclando.\r\n");
                                 output_low(dosificandoB);
                                 output_high(mezclando);
                                 output_low(control_calidad);
                                 output_low(dispensando);
                                 
                                if (vibracion_alta == 1)
                                {
                                         for (int k=0 ; k<ciclos ; k++)   // vibra durante 12 seg
                                         {
                                             PE();
                                             duty_servo_Ma = 3;    // 300us ===> 0 grados
                                             delay_ms(300);
                                             duty_servo_Ma = 10;    // 1000us ===> 90 grados
                                             delay_ms(300);
                                         }
                                }
                                else
                                {
                                         for (int16 k=0 ; k<ciclos ; k++)    // vibra durante 16 seg
                                               {
                                                  PE();
                                                  duty_servo_Ma = 3;    // 300us ===> 0 grados
                                                  delay_ms(300);
                                                  duty_servo_Ma = 20;    // 2000us ===> 90 grados
                                                  delay_ms(300);
                                               }
                                }
                                
             
            
                              
                
           // Se comprueba la Calidad del liquido
           output_low(dosificandoA);
                                 printf("control_calidad.\r\n");
                                 output_low(dosificandoB);
                                 output_low(mezclando);
                                 output_high(control_calidad);
                                 output_low(dispensando);
                                while(buena_calidad==0)
                                {
                                PE(); 
                                 set_adc_channel(2);               //potenciometro del sensor de calidad
                                 delay_us(100);
                                 adc = read_adc(ADC_START_AND_READ);   // calidad 0-5v....0-1023.....
                                                                       // 0-3.3v.......0-675....
                                 calidad = ((adc*100)/675);  // calidad de 0-100 unidades de conductividad
                                 printf("calidad: %Lu\r\n", calidad);
                                delay_ms(300);
                                
                                if (calidad > calidad_minima && calidad < calidad_maxima)  // buena conductividad
                                {
                                       printf("calidad buena!!:\r\n");
                                       delay_ms(1000);                         //M
                                       buena_calidad= 1;
                                }
                                else  // si no esta en rango de conductividad adecuada pregunta:
                                {
                                     flag_int = 0;  // borramos el aviso de recepcion de datos.
                                     printf("Condiciones de calidad malas. \r\n");
                                     printf("Elige ReM o Desc. \r\n");
                                     while(flag_int == 0)
                                     {
                                           // se queda esperando hasta que llegue una trama de recepcion de datos por INT_RDA 
                                     }
                                     
                                     if (strcmp(buffer_rx, ReM)==0)
                                     {
                                           if (vibracion_alta == 1)
                                            {
                                                     for (int k=0 ; k<ciclos ; k++)   // vibra durante 12 seg
                                                     {
                                                       PE();
                                                         duty_servo_Ma = 3;    // 300us ===> 0 grados
                                                         delay_ms(300);
                                                         duty_servo_Ma = 10;    // 1000us ===> 90 grados
                                                         delay_ms(300);
                                                     }
                                            }
                                            else
                                            {
                                                     for (int16 k=0 ; k<ciclos ; k++)    // vibra durante 16 seg
                                                           {
                                                             PE();
                                                              duty_servo_Ma = 3;    // 500us ===> 0 grados
                                                              delay_ms(300);
                                                              duty_servo_Ma = 20;    // 2500us ===> 90 grados
                                                              delay_ms(300);
                                                           }
                                            } 
                                     }
                                     else if(strcmp(buffer_rx, Desc)==0) // descartar
                                     {
                                          output_high(EV);
                                          delay_ms(tiempo_dispensar);
                                          output_low(EV);
                                          morir=1;
                                          break;                               // M
                                     }
                                }
                                }
                 
                           
                           buena_calidad= 0;                                   // M
                   
                          if (morir==0)
                          {
                    /// MOVER PLATAFORMA 
                      PE();
                      output_low(dosificandoA);
                                 printf("dispensando.\r\n");
                                 output_low(dosificandoB);
                                 output_low(mezclando);
                                 output_low(control_calidad);
                                 output_high(dispensando);
                                             duty_servo_MT = 3;    // 300us ===> 0 grados
                                             delay_ms(1000);
                                             duty_servo_MT = 11;    // 1000us ===> 90 grados
                                             output_high(EV);
                                              PE();
                                             delay_ms(tiempo_dispensar);       // M
                                             OUTPUT_LOW(EV);
                                             duty_servo_MT = 20;    // 2000us ===> 180 grados
                                              PE();
                                             delay_ms(3000);
                                             duty_servo_MT = 3;    // 300us ===> 0 grados
                                              PE();
                                             delay_ms(1000);
                                             
                                             //iniciar=0;                        // M
                                             output_low(dispensando);         // M
                          }     
          }
          morir = 0;
          alertaa = 0;
          iniciar=0;                        // M
         }
                        
}








void MOVER_STEPP_MOTOR_1()
{
                           
                                 for(int16 j=0 ; j<numero_de_pasos_stepp_1 ; j++)   // cantidad de pasos a repetir (ejemp. 1400)
                                 {
                         PE();
                                           if (reg_desplazamiento1 == 0b00001100)////  1100 1001 0011 0110
                                             {                                    
                                                reg_desplazamiento1 = 0b00001001;
                                                output_b (reg_desplazamiento1);
                                                delay_ms(time_stepp);
                                             }
                                           else if (reg_desplazamiento1 == 0b00001001)////  1100 1001 0011 0110
                                             {
                                                reg_desplazamiento1 = 0b00000011;
                                                output_b (reg_desplazamiento1);
                                                delay_ms(time_stepp);
                                             }
                                             else if (reg_desplazamiento1 == 0b00000000)////  1100 1001 0011 0110
                                             {
                                                reg_desplazamiento1 = 0b00000011;
                                                delay_ms(time_stepp);
                                             }
                                           else
                                             {
                                                reg_desplazamiento1 = reg_desplazamiento1 << 1;         // aunque cambie el argumento del output_b() este no cambia por el lach. a menos que se llame.
                                                output_b (reg_desplazamiento1);
                                                delay_ms(time_stepp);
                                             }
                                       }

}



void MOVER_STEPP_MOTOR_2()
{
                           
                                 for(int16 j=0 ; j<numero_de_pasos_stepp_2 ; j++)   // cantidad de pasos a repetir (ejemp. 1000)
                                 {
                         PE();
                                           if (reg_desplazamiento2 == 0b11000000)////  1100 1001 0011 0110
                                             {                                    
                                                reg_desplazamiento2 = 0b10010000;
                                                output_b (reg_desplazamiento2);
                                                delay_ms(time_stepp);
                                             }
                                           else if (reg_desplazamiento2 == 0b10010000)////  1100 1001 0011 0110
                                             {
                                                reg_desplazamiento2 = 0b00110000;
                                                output_b (reg_desplazamiento2);
                                                delay_ms(time_stepp);
                                             }
                                             else if (reg_desplazamiento2 == 0b00000000)////  1100 1001 0011 0110
                                             {
                                                reg_desplazamiento2 = 0b11000000;
                                                delay_ms(time_stepp);
                                             }
                                           else
                                             {
                                                reg_desplazamiento2 = reg_desplazamiento2 << 1;         // aunque cambie el argumento del output_b() este no cambia por el lach. a menos que se llame.
                                                output_b (reg_desplazamiento2);
                                                delay_ms(time_stepp);
                                             }
                                       }

}




void RECEPCION_PARCIAL()
{
            int k=0;
                            flag_comando = 0;
                            
                            while (flag_comando == 0)  
                            {
                                 if(buffer_rx[k] == ':')
                                 {
                                    flag_comando = 1;
                                    comando[k] = '\0';
                                 }
                                 else
                                 {
                                    comando[k] = buffer_rx[k];
                                 }
                                 k++; 
                            }      
                            
                            int k_1=0;
                            flag_comando = 0;
                            
                            while (flag_comando == 0)  
                            {
                                 if(buffer_rx[k] == ','  ||  buffer_rx[k] == '\0')
                            
                                 {
                                    flag_comando = 1; 
                                 }
                                 else
                                 {
                                    parametro_1[k_1] = buffer_rx[k];
                                    k_1++;
                                 }
                                 k++; 
                            }  
                            
                            int k_2=0;
                            if (buffer_rx[k-1] == '\0')
                            {flag_comando = 1;}
                            else
                            {flag_comando = 0;}
                            
                            
                            while (flag_comando == 0)  
                            {
                                 if(buffer_rx[k] == '\0')
                                 {
                                    flag_comando = 1; 
                                 }
                                 else
                                 {
                                    parametro_2[k_2] = buffer_rx[k];
                                    k_2++;
                                 }
                                 k++; 
                            }  
                          
                         //a = atol(comando);
                         b = atol(parametro_1);
                         c = atol(parametro_2);

}

void Alerta()
{
      while(alertaa==0)
      {
                           memset(buffer_rx, 0, 15);                           // M
                            memset(comando, 0, 7);                           // M
                            memset(parametro_1, 0, 5);                           // M
                            memset(parametro_2, 0, 5);                           // M
                     printf("Alguno de los tanques esta en su nivel critico. \r\n");
                     delay_ms(1000);
                     flag_int = 0;  // borramos el aviso de recepcion de datos.
                         output_low(EV);
                         duty_servo_Ma = 6;                                    //M
                         duty_servo_MT =6;
                            while(flag_int == 0)
                            {
                                  // se queda esperando hasta que llegue una trama de recepcion de datos por INT_RDA 
                            }    
                      RECEPCION_PARCIAL();  /// Funcion que separa comando(NIV) Parametro_1 (10) y parametro_2 (0) antes y despues de la coma (,)
                        if (strcmp(comando, REA_OE) == 0)
                        {alertaa = 1;
                         morir=1;
                        }
      }
}

void PE()
{

 
 //if(flag_int ==1)
 //{
 //printf("%s \r\n", buffer_rx);
 
 if(PAR==1)
  {
  
         while(paro==0)
      {
                         printf("Parada de Emergencia presionada. \r\n");
                         delay_ms(10);
                         flag_int = 0;  // borramos el aviso de recepcion de datos.
                         output_low(EV);
                         printf("MIRA ZAHI. \r\n");
                         duty_servo_Ma = 6;
                         duty_servo_MT =6;
                         output_high(dosificandoA);
                          output_high(dosificandoB);
                          output_high(mezclando);
                          output_high(control_calidad);
                          output_high(dispensando);
                           memset(buffer_rx, 0, 15);
                           printf("QUE PASA PUES. \r\n");
                            while(flag_int == 0)
                            {
                                  // se queda esperando hasta que llegue una trama de recepcion de datos por INT_RDA 
                            }    
     
                        if (strcmp(buffer_rx, REA_OE) == 0)
                        
                        {paro = 1;
                         PAR = 0;}
                        
                        printf("Salimos de la Parada de Emergencia. \r\n");
      }
     
  }
 //  flag_int = 0;
 //}
  if (input(paro_emerg) == 1)
  {
      while(paro==0)
      {
                         printf("Parada de Emergencia presionada. \r\n");
                         delay_ms(10);
                         flag_int = 0;  // borramos el aviso de recepcion de datos.
                         output_low(EV);
                         duty_servo_Ma = 6;                                    //M
                         duty_servo_MT =6;
                         
                          output_high(dosificandoA);
                          output_high(dosificandoB);
                          output_high(mezclando);
                          output_high(control_calidad);
                          output_high(dispensando);
                          
                           while(flag_int == 0)
                            {
                                  // se queda esperando hasta que llegue una trama de recepcion de datos por INT_RDA 
                            }    
     
                        if (strcmp(buffer_rx, REA_OE) == 0)                    //M
                        {paro = 1;
                        printf("Salimos de la Parada de Emergencia. \r\n");
                        
                        }
      }
  }
  
  
     
       
  
  
 paro=0;                                                                      /// M
}
