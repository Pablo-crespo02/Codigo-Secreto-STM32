# Código secreto con microcontrolador STM32

> 🚧 **Proyecto en desarrollo.** La arquitectura, el diseño y la documentación pueden cambiar a medida que avance el trabajo.

Sistema embebido basado en un microcontrolador **STM32F407 (ARM Cortex-M4)**. El usuario introduce un código secreto mediante pulsadores y un display, y el sistema comprueba si es correcto. Combina entradas digitales y analógicas con indicadores visuales.

Proyecto académico de la asignatura **Sistemas Electrónicos Digitales**, Universidad Politécnica de Madrid (ETSIDI).

## Objetivo

Diseñar e implementar un firmware embebido que integre:

- **Interfaz de usuario**: introducción de dígitos con pulsadores y visualización en un display de 7 segmentos.
- **Gestión de eventos por interrupciones**: respuesta inmediata a las pulsaciones del usuario sin bloquear el programa principal, con filtrado de rebotes.
- **Adquisición analógica**: lectura de señales mediante el convertidor analógico-digital del microcontrolador.
- **Control por PWM**: regulación de actuadores e indicadores luminosos con los temporizadores hardware.
- **Lógica de validación**: comprobación del código introducido y respuesta del sistema según el resultado.

## Enfoque de diseño

- Programación en **C** sobre la capa de abstracción de hardware (HAL) de ST.
- Arquitectura **orientada a eventos**: las interrupciones registran lo que ocurre y el programa principal lo procesa.
- Configuración de periféricos (GPIO, ADC, temporizadores, interrupciones) con STM32CubeMX.
- Desarrollo **incremental**: cada periférico se prueba por separado antes de integrarlo en el sistema completo.

## Herramientas y hardware

- **Lenguaje:** C
- **Entorno:** STM32CubeIDE / STM32CubeMX
- **Microcontrolador:** STM32F407VG (placa STM32F4 Discovery)
- **Periféricos:** pulsadores, display de 7 segmentos, potenciómetro y LEDs

## Equipo

- Javier Monrió
- Pablo Crespo
- Gonzalo Castro

---

*Este README se actualizará con diagramas, instrucciones de uso e imágenes del montaje cuando el proyecto esté terminado.*
