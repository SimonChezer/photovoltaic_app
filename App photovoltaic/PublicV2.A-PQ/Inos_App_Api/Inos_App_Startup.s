        MODULE  ?cstartup

        SECTION CSTACK:DATA:NOROOT(3)
        SECTION .intvec:CODE:NOROOT(2)

        EXTERN  Inos_App_Init  
        EXTERN  Inos_App_Trap  
        EXTERN  main    
        EXTERN  exit 
        PUBLIC  __vector_table
        
        DATA
__vector_table
        DCD     sfe(CSTACK)
        DCD     Reset_Handler
        DCD     Inos_App_Trap

        THUMB
        PUBWEAK Reset_Handler
        SECTION .text:CODE:NOROOT:REORDER(2)
Reset_Handler        
        bl      Inos_App_Init
        bl      main
        bl      exit
        END
/*********************************** END OF FILE ******************************/
