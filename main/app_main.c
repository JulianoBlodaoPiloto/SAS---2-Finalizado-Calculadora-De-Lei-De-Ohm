#include <stdio.h>                     
#include "freertos/FreeRTOS.h"         
#include "freertos/task.h"             
#include "esp_log.h"                   
#include "driver/gpio.h"               

#include "HCF_ADC.h"                   
#include "HCF_IOTEC.h"                 
#include "HCF_LCD.h"                   
#include "HCF_MP.h"                    
#include "HCF_SOFT.h"                  

static const char *TAG = "Placa";      
char exibir[40];                       
uint32_t adcvalor;                     

void inicializacao() {
    limpar_lcd();                      
    escreve_lcd(1,0,"Calculadora Do JuJuh"); 
    escreve_lcd(2,0,"Iniciando...");   
    vTaskDelay(2000 / portTICK_PERIOD_MS); 
    limpar_lcd();                      
}

void app_main(void) {
    iniciar_iotec();                   
    iniciar_lcd();                     
    esp_err_t init_result = iniciar_adc_CHX(6); 
    if (init_result != ESP_OK) {       
        ESP_LOGE("MAIN", "Erro ao inicializar ADC");
    }

    inicializacao();                   

    escreve_lcd(1,0, " Selecione o modo "); 
    escreve_lcd(2,10, "[1]Ohm [2]Basica [3]Resistencia");

    //iniciar_adc_CHX(6);

    while (1) {                        
        char tecla = le_teclado();   
        adc_CHX(&adcvalor, 6);  

        // ---------------- MODO LEI DE OHM ----------------
        if (tecla == '1') {            
            limpar_lcd();              
            escreve_lcd(1,0,"Modo: Lei de Ohm"); 

            float I = 0, R = 0;        
            char buffer[16]; int pos=0; int controle=0; 

            escreve_lcd(2,0,"Digite Corrente:");
            while (controle==0) {      
                tecla = le_teclado();  
                if (tecla >= '0' && tecla <= '9') { 
                    buffer[pos++] = tecla; buffer[pos]='\0'; 
                    escreve_lcd(2,0,buffer); 
                } else if (tecla=='C') { I=atof(buffer); controle=1; } 
                else if (tecla=='=') { goto menu; }                    
                vTaskDelay(100/portTICK_PERIOD_MS); 
            }

            pos=0; buffer[0]='\0'; controle=0;
            limpar_lcd();
            escreve_lcd(1,0,"Digite Resistencia:");
            while (controle==0) {
                tecla = le_teclado();
                if (tecla >= '0' && tecla <= '9') {
                    buffer[pos++] = tecla; buffer[pos]='\0';
                    escreve_lcd(2,0,buffer);
                } else if (tecla=='C') { R=atof(buffer); controle=1; } 
                else if (tecla=='=') { goto menu; }                    
                vTaskDelay(100/portTICK_PERIOD_MS);
            }

            float V = I * R;           
            limpar_lcd();
            sprintf(exibir,"V=%.2f V", V); 
            escreve_lcd(1,0,exibir);   
            vTaskDelay(3000/portTICK_PERIOD_MS); 
        }

        // ---------------- MODO CALCULADORA BÁSICA ----------------
        else if (tecla == '2') {       
            limpar_lcd();
            escreve_lcd(1,0,"Modo: Basica");

            float a=0,b=0; char op=0;
            char buffer[16]; int pos=0; int controle=0;

            escreve_lcd(2,0,"Digite 1o numero:");
            while (controle==0) {
                tecla = le_teclado();
                if (tecla >= '0' && tecla <= '9') {
                    buffer[pos++] = tecla; buffer[pos]='\0';
                    escreve_lcd(2,0,buffer);
                } else if (tecla=='C') { a=atof(buffer); controle=1; } 
                else if (tecla=='=') { goto menu; }                    
                vTaskDelay(100/portTICK_PERIOD_MS);
            }

            limpar_lcd();
            escreve_lcd(1,0,"Escolha operacao:");
            escreve_lcd(2,0,"+ - * /");
            while (op==0) {
                tecla = le_teclado();
                if (tecla=='+'||tecla=='-'||tecla=='*'||tecla=='/') {
                    op=tecla;
                    escreve_lcd(2,0,&op);
                }
                else if (tecla=='=') { goto menu; } 
                vTaskDelay(100/portTICK_PERIOD_MS);
            }

            pos=0; buffer[0]='\0'; controle=0;
            limpar_lcd();
            escreve_lcd(1,0,"Digite 2o numero:");
            while (controle==0) {
                tecla = le_teclado();
                if (tecla >= '0' && tecla <= '9') {
                    buffer[pos++] = tecla; buffer[pos]='\0';
                    escreve_lcd(2,0,buffer);
                } else if (tecla=='C') { b=atof(buffer); controle=1; } 
                else if (tecla=='=') { goto menu; }                    
                vTaskDelay(100/portTICK_PERIOD_MS);
            }

            float resultado=0;
            switch(op) {
                case '+': resultado=a+b; break;
                case '-': resultado=a-b; break;
                case '*': resultado=a*b; break;
                case '/': resultado=(b!=0)?a/b:0; break;
            }

            limpar_lcd();
            sprintf(exibir,"%.2f%c%.2f=%.2f",a,op,b,resultado);
            escreve_lcd(1,0,exibir);
            vTaskDelay(3000/portTICK_PERIOD_MS);
        }

        // ---------------- MODO MEDIR RESISTÊNCIA ----------------
        else if (tecla == '3') {       
            limpar_lcd();
            escreve_lcd(1,0,"Modo: Medir Res");

            float Vcc = 3.3;  
            float Vadc = ((float)adcvalor * Vcc / 4095.0);  
            float Rref = 100.0;  // resistor de referência 10k

            // Fórmula derivada do quadro: Rx = (Vcc * Rref / Vadc) - Rref
            float resistencia = ((Vcc * Rref) / Vadc) - Rref;  

            sprintf(exibir,"R=%.0f V=%.2f AD=%"PRIu32"", resistencia, Vadc, adcvalor); 
            escreve_lcd(2,21,exibir);   
            vTaskDelay(3000/portTICK_PERIOD_MS); 
        }

        // ---------------- MENU ----------------
        menu:
        limpar_lcd();
        escreve_lcd(1,0,"Selecione o modo"); 
        escreve_lcd(2,0,"[1]Ohm [2]Basica [3]Resistencia");

        ESP_LOGI(TAG,"%"PRIu32"  ", adcvalor); 
        vTaskDelay(200 / portTICK_PERIOD_MS);  
    }
}
