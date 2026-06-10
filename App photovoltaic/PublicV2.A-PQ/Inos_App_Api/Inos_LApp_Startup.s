


        MODULE  ?cstartup

        SECTION CSTACK:DATA:NOROOT(3)
        SECTION .intvec:CODE:NOROOT(2)

        EXTERN  Inos_App_Init  
        EXTERN  main    
        PUBLIC  __vector_table
        
        DATA
__vector_table
        DCD     0
        DCD     Reset_Handler
        DCD     main

        THUMB
        PUBWEAK Reset_Handler
        SECTION .text:CODE:NOROOT:REORDER(2)
Reset_Handler        
        LDR     R0, = 0xE000ED0C
        LDR     R1, = 0x05FA0304
        STR     R1, [R0]
        END



