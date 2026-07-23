import { Controller, Post, Get, Param, Body } from '@nestjs/common';
import { MqttService } from './mqtt.service';
import { DeviceStateService } from './device-state.service';

@Controller('devices')
export class DeviceController {
  constructor(
    private mqttService: MqttService,
    private stateService: DeviceStateService,
  ) {}

  @Get(':deviceId/state')
  getState(@Param('deviceId') deviceId: string) {
    return this.stateService.getState(deviceId);
  }

  @Post(':deviceId/led/on')
  turnOn(@Param('deviceId') deviceId: string) {
    this.mqttService.publishCommand(deviceId, 'LED_ON');
    return { status: 'command_sent', command: 'LED_ON' };
  }

  @Post(':deviceId/led/off')
  turnOff(@Param('deviceId') deviceId: string) {
    this.mqttService.publishCommand(deviceId, 'LED_OFF');
    return { status: 'command_sent', command: 'LED_OFF' };
  }

  @Post(':deviceId/reboot')
  reboot(@Param('deviceId') deviceId: string) {
    this.mqttService.publishCommand(deviceId, 'REBOOT');
    return { status: 'command_sent', command: 'REBOOT' };
  }

  @Post(':deviceId/factory-reset')
  factoryReset(@Param('deviceId') deviceId: string) {
    this.mqttService.publishCommand(deviceId, 'FACTORY_RESET');
    return { status: 'command_sent', command: 'FACTORY_RESET' };
  }

  @Post(':deviceId/ota')
  otaUpdate(@Param('deviceId') deviceId: string, @Body('version') version?: string) {
    const targetVersion = version || '1.1.0'; // Default to next version
    this.mqttService.publishUpdate(deviceId, targetVersion);
    return { status: 'command_sent', command: 'OTA_UPDATE', targetVersion };
  }
}
