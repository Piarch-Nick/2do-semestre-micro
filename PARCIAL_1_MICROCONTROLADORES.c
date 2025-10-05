#include <PARCIAL_1_MICROCONTROLADORES.h>

//// configuraciones ////
#fuses nowdt    //desactiva perro guardian. es un temporizador que reinicia el microcontrolador si detecta que el programa se ha quedado atascado en un bucle infinito
#fuses xt         // para configurar el pic a frecuencias de clk mas de 8M Hz. 
#fuses noprotect  //permite que el código almacenado en el microcontrolador pueda ser leído por dispositivos externos, lo cual puede ser útil durante el desarrollo y la depuración, pero no es recomendable para productos finales donde se desea proteger la propiedad intelectual.
//#fuses nomclr     //El fusible NOMCLR desactiva la función de Master Clear (MCLR) del microcontrolador. Cuando NOMCLR está activado, el pin MCLR se convierte en una entrada digital normal en lugar de ser utilizado para reiniciar el microcontrolador1. Esto puede ser útil si necesitas más pines de entrada/salida y no necesitas la función de reinicio externo.
//#fuses novregen   // se utiliza para desactivar la función de Voltage Regulator Enable (VREGEN) en algunos microcontroladores PIC. Esta función controla el regulador de voltaje interno del microcontrolador.. Al usar #FUSES NOVREGEN, se desactiva esta función, lo que puede ser útil en situaciones donde se utiliza una fuente de alimentación externa regulada o cuando se desea reducir el consumo de energía
////

//////////Definicion de Puertos////////////////////
///////////////////////////////////////////////////
#define E_R_D      pin_c0    // ENABLE_RUEDA_DERECHA
#define A_R_D      pin_c1    // AVANCE_RUEDA_DERECHA
#define R_R_D      pin_a5    // RETROCESO_RUEDA_DERECHA

#define E_R_I      pin_d3    // ENABLE_RUEDA_IZQUIERDA
#define A_R_I      pin_b1    // AVANCE_RUEDA_IZQUIERDA
#define R_R_I      pin_b2    // RETROCESO_RUEDA_IZQUIERDA

#define I_E        pin_b0    // ENTRADA INTERRUPCION EXTERNA
#define BUZZER     pin_d0    // BUZZER
#define S_I        pin_a1    // ENTRADA SENSOR INFRARROJO IZQUIERDO
#define S_R        pin_a2    // ENTRADA SENSOR INFRARROJO RECTO
#define S_D        pin_a3    // ENTRADA SENSOR INFRARROJO DERECHO
   //////////////////////////////


////// Definicion de variables ///////
#define inicio_0              0    //estado 0 
#define mover_recto_1         1    //estado 1 
#define mover_izquierda_2     2    //estado 2
#define mover_derecha_3       3    //estado 3
#define final_carrera_4       4    //estado 4
////////////////////////////////////


   
// Manejo de Puertos //
#use standard_io(a)
#use standard_io(b)
#use standard_io(c)
#use standard_io(d)
////




//// inicializacion de variables globales ////
int duty_cicle;
int count_aux;
int1 inicio;
int estado_actual;
int count1;
int16 count_buzzer;
int16 f_buzzer;
// banderas creadas para el control del flujo:
short flag_derecha;
short flag_izquierda;
short flag_recto;
short choque_dos_ruedas;
short choque_rueda_derecha;
short choque_rueda_izquierda;
short retroceder_derecha;
short retroceder_izquierda;
short hola;
/////////////


//// Prototipos de Funciones 
void initial ();
void elegir_estado_actual();
void ejecutar_estado_actual();
void choque();
//////////////////////////////////



#INT_EXT
void  EXT_isr(void)  // ENTRA CUANDO CHOCA ALGUNO DE LOS 3 SENSORES DE CHOQUE (CHOCA ==> 1)
{
      disable_interrupts(Global);

      if (flag_derecha == 1)
      {
            choque_rueda_derecha = 1;     // si choquo con la rueda derecha encendida se levanta bandera
      }
      else if (flag_izquierda == 1)
      {
            choque_rueda_izquierda = 1;   // si choquo con la rueda izquierda encendida se levanta bandera
      }
      else if (flag_recto == 1)
      {
            choque_dos_ruedas = 1;   // si choquo con las dos ruedas encendidas se levanta bandera
      }
      
      enable_interrupts(global);
      enable_interrupts(INT_TIMER0);
      enable_interrupts(INT_EXT);
      set_timer0(100); //ajustar
}


#INT_TIMER0
void  TIMER0_isr(void)   // entra cada 156us   // posiblemente se demore mas (200us) debido al retardo dentro del timer0.
{
      
      if(count1 == 10)      //perido 1.56ms  // f=641 hz
      { 
      /////////////////////
               if(retroceder_derecha == 1)
                  {
                         output_bit(R_R_D,1);   // RETROCEDE_RUEDA_DERECHA
                         output_bit(A_R_D,0);
                  }
               else
               {
                         output_bit(R_R_D,0);
                         output_bit(A_R_D,1);  // AVANCE_RUEDA_DERECHA. POR DEFAULT
               }
     ////////////////////////////
     ////////////////////////////
               if(retroceder_izquierda == 1)
                  {
                         output_bit(R_R_I,1);   // RETROCEDE_RUEDA_IZQUIERDA
                         output_bit(A_R_I,0);
                  }
               else
               {
                         output_bit(R_R_I,0);
                         output_bit(A_R_I,1);  // AVANCE_RUEDA_IZQUIERDA.  POR DEFAULT
               }
     ///////////////////////////
            count1=0;
      
      
      }
      else if (count1 < 10)              //   0<duty<10  ==>   (10-->100%) (5-->50%) (1-->10%) 
      {
             if(count1 == duty_cicle)
             {
             ///////////////////
                         output_bit(R_R_D,0);   // RETROCEDE_RUEDA_DERECHA
                         output_bit(A_R_D,0);   // AVANCE_RUEDA_DERECHA
                         output_bit(R_R_I,0);   // RETROCEDE_RUEDA_IZQUIERDA
                         output_bit(A_R_I,0);   // AVANCE_RUEDA_IZQUIERDA
              }
              count1++;
      }
      ///////////////////////////////////BUZZER/////////////////////////
      /////////////////////////////////////////////////////////////
      if (count_buzzer == f_buzzer)      // 1 (641 hz) < f_buzzer < 60 (10 hz)
      {
            output_bit(BUZZER,1);
            count_buzzer = 0;
      }
      else if (count_buzzer < f_buzzer)
      {
            if(count_buzzer == f_buzzer/2)
            {
                   output_bit(BUZZER,0);
            }
            count_buzzer++;
      }
      
      set_timer0(110); //ajustado para evitar problema muy profundo.
       
}









void main()
{
   setup_timer_0(RTCC_INTERNAL|RTCC_DIV_1|RTCC_8_BIT);
   set_timer0(100);                  // cada tic de 1us // desborda en 156us // 
   
   enable_interrupts(INT_TIMER0);
   enable_interrupts(GLOBAL);
   enable_interrupts(INT_EXT);
   EXT_INT_EDGE(L_TO_H);
   enable_interrupts(GLOBAL);
  
   initial();      // inicializar variables
   
   
   /////////////////         
                             delay_ms(500);
                             retroceder_derecha = 0;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ADELANTE 
                             retroceder_izquierda = 0;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ADELANTE
                             duty_cicle = 5; // mitad de velocidad
                             output_high(E_R_D); // habilitamos la rueda derecha
                             output_high(E_R_I); // habilitamos la rueda izquierda
                             inicio=0;   /// por default el inicio es no exitoso
                             for(int16 k=0 ; k<1000 ; k++)
                             {
                                 if(input(S_I)==1 && input(S_D)==1)  // si detecta la linea de inicio se sale del ciclo 'for'
                                 {
                                       k = 1000;
                                       inicio = 1;   // inicio exitoso!!
                                 }
                                 delay_ms(1);  // garantiza que el ciclo 'for' demore un segundo buscando la linea de inicio.
                             }
                             if (inicio==1)  // si inicio exitoso entonces paramos
                             {
                                 duty_cicle = 0; // cero de velocidad
                                 output_low(E_R_D); // deshabilitamos la rueda derecha
                                 output_low(E_R_I); // deshabilitamos la rueda izquierda
                             }
                             else if (inicio==0) // si inicio no exitoso entonces muevete y alarma.
                             {
                                  count_aux = 0;   // contador para contar las 3 busquedas 
                                  while(inicio ==0)  // se queda aqui mientras no detecte la linea de inicio
                                  {
                                        if (count_aux == 3)
                                        {
                                             while(1)
                                             {
                                                f_buzzer = 30; 
                                             }
                                        }
                                        output_high(E_R_D); // habilitamos la rueda derecha
                                        output_low(E_R_I); // deshabilitamos la rueda izquierda
                                        delay_ms(300);     //tiempo para que gire aproximadamente 90grados
                                        output_high(E_R_D); // habilitamos la rueda derecha
                                        output_high(E_R_I); // habilitamos la rueda izquierda
                                        for(int16 k=0 ; k<1000 ; k++)  // busca la linea por un segundo
                                        {
                                          if(input(S_I)==1 && input(S_D)==1)  // si detecta la linea de inicio se sale del ciclo 'for'
                                          {
                                                k = 1000; //garantiza que se salga del 'for''
                                                inicio = 1;   // inicio exitoso!!
                                          }
                                          delay_ms(1);  // garantiza que el ciclo 'for' demore un segundo buscando la linea de inicio.
                                        }
                                        count_aux++;
                                  }
                             }
   while(TRUE)        // entra en este 'while(true)' si y solo si el inicio es exitoso!!
   {
      elegir_estado_actual();    // maquina de mealy que, en funcion del estado actual y de las entradas decide cual es su estado futuro...
      ejecutar_estado_actual();  // ejecuta el estado correspodiente..
   }

}


void initial ()
{
duty_cicle =0;
count_aux = 0;
inicio = 0;
estado_actual = inicio_0;
count1 = 0;
count_buzzer = 0;
f_buzzer = 0;
flag_derecha = 0;
flag_izquierda = 0;
flag_recto = 0;
choque_dos_ruedas = 0;
choque_rueda_derecha = 0;
choque_rueda_izquierda = 0;
retroceder_derecha = 0;
retroceder_izquierda = 0;
hola=0;

output_bit(E_R_I,0);   // ENABLE_RUEDA_IZQUIERDA
output_bit(A_R_I,0);   // AVANCE_RUEDA_IZQUIERDA
output_bit(R_R_I,0);   // RETROCESO_RUEDA_IZQUIERDA

output_bit(E_R_D,0);   // ENABLE_RUEDA_DERECHA
output_bit(A_R_D,0);   // AVANCE_RUEDA_DERECHA
output_bit(R_R_D,0);   // RETROCESO_RUEDA_DERECHA

output_bit(BUZZER,0);   // BUZZER
}












void elegir_estado_actual()
{
        if(choque_rueda_derecha==1 || choque_rueda_izquierda==1 || choque_dos_ruedas==1)
        {
            choque();
        }
   else if (estado_actual==inicio_0 && input(S_R)==1)  // si detecta sensor del medio camina recto
         {
            estado_actual = mover_recto_1;
            delay_ms(100);
         }
   else if (estado_actual==inicio_0 && input(S_D)==1) // si detecta sensor derecho gira rueda izquierda
      {                       
         estado_actual = mover_izquierda_2;   
         delay_ms(100);
      }
   else if (estado_actual==inicio_0 && input(S_I)==1) // si detecta sensor izquierdo gira rueda derecha
      {                       
         estado_actual = mover_derecha_3;
         delay_ms(100);
      }
     
        
   else if (estado_actual==mover_recto_1 && input(S_I)==1 && input(S_D)==1 && input(S_R)==1) 
      {
         estado_actual = final_carrera_4;   /// si detecta los 3 sensores se acabo esto!!
      }
   else if (estado_actual==mover_recto_1 && input(S_D)==1)
      {                       
         estado_actual = mover_izquierda_2;   
      }
   else if (estado_actual==mover_recto_1 && input(S_I)==1)   // boton de guardar2 presionado
      {
         estado_actual = mover_derecha_3;
      }
   
      
   else if (estado_actual==mover_derecha_3 && input(S_I)==1 && input(S_D)==1 && input(S_R)==1) 
      {
         estado_actual = final_carrera_4;   /// si detecta los 3 sensores se acabo esto!!
      }  
   else if (estado_actual==mover_derecha_3 && input(S_R)==1 && input(S_I)==0) 
      {                       
         estado_actual = mover_recto_1;   
      }
   else if (estado_actual==mover_derecha_3 && input(S_D)==1) 
      {                       
         estado_actual = mover_izquierda_2;   
      }
      
   else if (estado_actual==mover_izquierda_2 && input(S_I)==1 && input(S_D)==1 && input(S_R)==1) 
      {
         estado_actual = final_carrera_4;   /// si detecta los 3 sensores se acabo esto!!
      }   
   else if (estado_actual==mover_izquierda_2 && input(S_R)==1 && input(S_D)==0)   // boton de guardar2 presionado
      {
         estado_actual = mover_recto_1;
      }
   else if (estado_actual==mover_izquierda_2 && input(S_I)==1)   // boton de guardar2 presionado
      {
         estado_actual = mover_derecha_3;
      }
      
   else if (estado_actual==final_carrera_4 && hola==1)   // boton de guardar2 presionado
      {
         estado_actual = mover_derecha_3;
      }    
   else 
        {estado_actual = estado_actual;}  
}




void ejecutar_estado_actual()
{
   switch (estado_actual)
      {
         case inicio_0:   //Estado cero
                              // busca algo
                             duty_cicle = 5;
                             output_high(E_R_D); // habilitamos la rueda derecha
                             output_low(E_R_I); // deshabilitamos la rueda izquierda       
                             
                  break;
       
         case mover_recto_1:  
         
                             retroceder_derecha = 0;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ADELANTE 
                             retroceder_izquierda = 0;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ADELANTE
                             duty_cicle = 9; // casi maxim de velocidad
                             output_high(E_R_D); // habilitamos la rueda derecha
                             output_high(E_R_I); // habilitamos la rueda izquierda
                             flag_derecha = 0;
                             flag_izquierda = 0;
                             flag_recto = 1;
                  break;
         
         case mover_izquierda_2:
                             
                           //  duty_cicle = 9; // casi maxim de velocidad
                             output_low(E_R_D); // deshabilitamos la rueda derecha
                             output_high(E_R_I); // habilitamos la rueda izquierda
                             flag_derecha = 0;
                             flag_izquierda = 1;
                             flag_recto = 0;
                  break;
         
          case mover_derecha_3:
                             
                          //   duty_cicle = 9; // casi maxim de velocidad
                             output_high(E_R_D); // habilitamos la rueda derecha
                             output_low(E_R_I); //  deshabilitamos la rueda izquierda
                             flag_derecha = 1;
                             flag_izquierda = 0;
                             flag_recto = 0;
                  break;
           
           case final_carrera_4:
                                    
                                   duty_cicle = 5; // cero de velocidad
                                   output_high(E_R_D); // habilitamos la rueda derecha
                                   output_high(E_R_I); // habilitamos la rueda izquierda
                                   inicio=0;
                                   for(int16 k=0 ; k<1000 ; k++)
                                   {
                                       if(input(S_I)==1 && input(S_D)==1 && input(S_R)==1)  // si detecta la linea de inicio se sale del ciclo 'for'
                                       {
                                             k = 1000;
                                             inicio = 1;   // inicio exitoso!!
                                       }
                                       delay_ms(1);  // garantiza que el ciclo 'for' demore 1 segundo buscando la linea de inicio.
                                   }
                                   if(inicio == 0)
                                   {
                                    while(1)
                                    {
                                   duty_cicle = 0; // cero de velocidad
                                   output_low(E_R_D); // deshabilitamos la rueda derecha
                                   output_low(E_R_I); // deshabilitamos la rueda izquierda
                                   f_buzzer = 100;
                                    }
                                   }
                                   else 
                                  {
                                   duty_cicle = 9; // 90% de velocidad
                                   output_low(E_R_D); // habilitamos la rueda derecha
                                   output_low(E_R_I); // habilitamos la rueda izquierda
                                   hola=1;
                                  }
      }
}


void choque()
{
      if(choque_rueda_derecha==1)
        {
                             retroceder_derecha = 1;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ATRAS 
                             retroceder_izquierda = 1;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ATRAS
                             duty_cicle = 5; // mitad de velocidad
                             output_high(E_R_D); // habilitamos la rueda derecha
                             output_low(E_R_I); // deshabilitamos la rueda izquierda
                             inicio=0;   /// no ha encontrado la linea negra
                             for(int16 k=0 ; k<10000 ; k++)
                             {
                                 if(input(S_R)==1)  // si detecta la linea negra
                                 {
                                       k = 10000;
                                       inicio = 1;   // recta encontrada!!
                                 }
                                 delay_ms(1);  // garantiza que el ciclo 'for' demore un segundo buscando la linea de inicio.
                             }
                             
                                 output_low(E_R_D); // deshabilitamos la rueda derecha
                                 output_low(E_R_I); // deshabilitamos la rueda izquierda
                                 delay_ms(500);
                                 duty_cicle = 5; // cero de velocidad
                                 output_high(E_R_D); // habilitamos la rueda derecha
                                 output_high(E_R_I); // habilitamos la rueda izquierda
                                 delay_ms(1000);
                                 while(1)
                                  {
                                   duty_cicle = 0; // cero de velocidad
                                   output_low(E_R_D); // deshabilitamos la rueda derecha
                                   output_low(E_R_I); // deshabilitamos la rueda izquierda
                                   f_buzzer = 50;
                                  }
        }
     else if(choque_rueda_izquierda==1)
        {
                             retroceder_derecha = 1;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ATRAS 
                             retroceder_izquierda = 1;  //SE GARANTIZA QUE LA RUEDA GIRE HACIA ATRAS
                             duty_cicle = 5; // mitad de velocidad
                             output_low(E_R_D); // deshabilitamos la rueda derecha
                             output_high(E_R_I); // habilitamos la rueda izquierda
                             inicio=0;   /// no ha encontrado la linea negra
                             for(int16 k=0 ; k<10000 ; k++)
                             {
                                 if(input(S_R)==1)  // si detecta la linea negra
                                 {
                                       k = 10000;
                                       inicio = 1;   // recta encontrada!!
                                 }
                                 delay_ms(1);  // garantiza que el ciclo 'for' demore un segundo buscando la linea de inicio.
                             }
                             
                                 output_low(E_R_D); // deshabilitamos la rueda derecha
                                 output_low(E_R_I); // deshabilitamos la rueda izquierda
                                 delay_ms(500);
                                 duty_cicle = 5; // cero de velocidad
                                 output_high(E_R_D); // habilitamos la rueda derecha
                                 output_high(E_R_I); // habilitamos la rueda izquierda
                                 delay_ms(1000);
                                 while(1)
                                  {
                                   duty_cicle = 0; // cero de velocidad
                                   output_low(E_R_D); // deshabilitamos la rueda derecha
                                   output_low(E_R_I); // deshabilitamos la rueda izquierda
                                   f_buzzer = 20;
                                  }
        }
     else if(choque_dos_ruedas==1)
        {
                           while(1)
                           {
                             duty_cicle = 0; // cero de velocidad
                             output_low(E_R_D); // deshabilitamos la rueda derecha
                             output_low(E_R_I); // deshabilitamos la rueda izquierda
                             f_buzzer = 7;
                           }
        }

}

