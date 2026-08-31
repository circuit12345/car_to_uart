################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../stm_vicp/Src/app.c \
../stm_vicp/Src/boot_req.c \
../stm_vicp/Src/can.c \
../stm_vicp/Src/fw_identity.c \
../stm_vicp/Src/gpio.c \
../stm_vicp/Src/hw_config_f1.c \
../stm_vicp/Src/hw_config_f4.c \
../stm_vicp/Src/isotp.c \
../stm_vicp/Src/log.c \
../stm_vicp/Src/obd.c \
../stm_vicp/Src/system_status.c \
../stm_vicp/Src/transport.c \
../stm_vicp/Src/uds.c \
../stm_vicp/Src/vicp.c \
../stm_vicp/Src/vicp_task.c 

OBJS += \
./stm_vicp/Src/app.o \
./stm_vicp/Src/boot_req.o \
./stm_vicp/Src/can.o \
./stm_vicp/Src/fw_identity.o \
./stm_vicp/Src/gpio.o \
./stm_vicp/Src/hw_config_f1.o \
./stm_vicp/Src/hw_config_f4.o \
./stm_vicp/Src/isotp.o \
./stm_vicp/Src/log.o \
./stm_vicp/Src/obd.o \
./stm_vicp/Src/system_status.o \
./stm_vicp/Src/transport.o \
./stm_vicp/Src/uds.o \
./stm_vicp/Src/vicp.o \
./stm_vicp/Src/vicp_task.o 

C_DEPS += \
./stm_vicp/Src/app.d \
./stm_vicp/Src/boot_req.d \
./stm_vicp/Src/can.d \
./stm_vicp/Src/fw_identity.d \
./stm_vicp/Src/gpio.d \
./stm_vicp/Src/hw_config_f1.d \
./stm_vicp/Src/hw_config_f4.d \
./stm_vicp/Src/isotp.d \
./stm_vicp/Src/log.d \
./stm_vicp/Src/obd.d \
./stm_vicp/Src/system_status.d \
./stm_vicp/Src/transport.d \
./stm_vicp/Src/uds.d \
./stm_vicp/Src/vicp.d \
./stm_vicp/Src/vicp_task.d 


# Each subdirectory must supply rules for building sources it contributes
stm_vicp/Src/%.o stm_vicp/Src/%.su stm_vicp/Src/%.cyclo: ../stm_vicp/Src/%.c stm_vicp/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DFAMILY_F4 -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I../stm_vicp/Inc -I../stm_vicp/Src -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-stm_vicp-2f-Src

clean-stm_vicp-2f-Src:
	-$(RM) ./stm_vicp/Src/app.cyclo ./stm_vicp/Src/app.d ./stm_vicp/Src/app.o ./stm_vicp/Src/app.su ./stm_vicp/Src/boot_req.cyclo ./stm_vicp/Src/boot_req.d ./stm_vicp/Src/boot_req.o ./stm_vicp/Src/boot_req.su ./stm_vicp/Src/can.cyclo ./stm_vicp/Src/can.d ./stm_vicp/Src/can.o ./stm_vicp/Src/can.su ./stm_vicp/Src/fw_identity.cyclo ./stm_vicp/Src/fw_identity.d ./stm_vicp/Src/fw_identity.o ./stm_vicp/Src/fw_identity.su ./stm_vicp/Src/gpio.cyclo ./stm_vicp/Src/gpio.d ./stm_vicp/Src/gpio.o ./stm_vicp/Src/gpio.su ./stm_vicp/Src/hw_config_f1.cyclo ./stm_vicp/Src/hw_config_f1.d ./stm_vicp/Src/hw_config_f1.o ./stm_vicp/Src/hw_config_f1.su ./stm_vicp/Src/hw_config_f4.cyclo ./stm_vicp/Src/hw_config_f4.d ./stm_vicp/Src/hw_config_f4.o ./stm_vicp/Src/hw_config_f4.su ./stm_vicp/Src/isotp.cyclo ./stm_vicp/Src/isotp.d ./stm_vicp/Src/isotp.o ./stm_vicp/Src/isotp.su ./stm_vicp/Src/log.cyclo ./stm_vicp/Src/log.d ./stm_vicp/Src/log.o ./stm_vicp/Src/log.su ./stm_vicp/Src/obd.cyclo ./stm_vicp/Src/obd.d ./stm_vicp/Src/obd.o ./stm_vicp/Src/obd.su ./stm_vicp/Src/system_status.cyclo ./stm_vicp/Src/system_status.d ./stm_vicp/Src/system_status.o ./stm_vicp/Src/system_status.su ./stm_vicp/Src/transport.cyclo ./stm_vicp/Src/transport.d ./stm_vicp/Src/transport.o ./stm_vicp/Src/transport.su ./stm_vicp/Src/uds.cyclo ./stm_vicp/Src/uds.d ./stm_vicp/Src/uds.o ./stm_vicp/Src/uds.su ./stm_vicp/Src/vicp.cyclo ./stm_vicp/Src/vicp.d ./stm_vicp/Src/vicp.o ./stm_vicp/Src/vicp.su ./stm_vicp/Src/vicp_task.cyclo ./stm_vicp/Src/vicp_task.d ./stm_vicp/Src/vicp_task.o ./stm_vicp/Src/vicp_task.su

.PHONY: clean-stm_vicp-2f-Src

