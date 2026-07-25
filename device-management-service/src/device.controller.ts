import { Controller, Post, Get, Param, Body, UseGuards, Req, HttpException, HttpStatus } from '@nestjs/common';
import { MqttService } from './mqtt.service';
import { DeviceStateService } from './device-state.service';
import { AuthGuard } from './auth.guard';

@Controller('devices')
export class DeviceController {
  constructor(
    private mqttService: MqttService,
    private stateService: DeviceStateService,
  ) {}

  /**
   * Verify that the authenticated user owns the given device.
   */
  private async verifyOwnership(userId: number, deviceId: string) {
    const ownerId = await this.stateService.getDeviceOwner(deviceId);
    if (ownerId !== userId) {
      throw new HttpException(
        'You do not own this device',
        HttpStatus.FORBIDDEN,
      );
    }
  }

  @Get(':deviceId/state')
  @UseGuards(AuthGuard)
  async getState(@Req() req: any, @Param('deviceId') deviceId: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    return this.stateService.getState(deviceId);
  }

  @Post(':deviceId/led/on')
  @UseGuards(AuthGuard)
  async turnOn(@Req() req: any, @Param('deviceId') deviceId: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    this.mqttService.publishCommand(deviceId, 'LED_ON');
    return { status: 'command_sent', command: 'LED_ON' };
  }

  @Post(':deviceId/led/off')
  @UseGuards(AuthGuard)
  async turnOff(@Req() req: any, @Param('deviceId') deviceId: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    this.mqttService.publishCommand(deviceId, 'LED_OFF');
    return { status: 'command_sent', command: 'LED_OFF' };
  }

  @Post(':deviceId/reboot')
  @UseGuards(AuthGuard)
  async reboot(@Req() req: any, @Param('deviceId') deviceId: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    this.mqttService.publishCommand(deviceId, 'REBOOT');
    return { status: 'command_sent', command: 'REBOOT' };
  }

  @Post(':deviceId/factory-reset')
  @UseGuards(AuthGuard)
  async factoryReset(@Req() req: any, @Param('deviceId') deviceId: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    this.mqttService.publishCommand(deviceId, 'FACTORY_RESET');
    return { status: 'command_sent', command: 'FACTORY_RESET' };
  }

  @Post(':deviceId/ota')
  @UseGuards(AuthGuard)
  async otaUpdate(@Req() req: any, @Param('deviceId') deviceId: string, @Body('version') version?: string) {
    await this.verifyOwnership(req.user.userId, deviceId);
    const targetVersion = version || '1.1.0'; // Default to next version
    this.mqttService.publishUpdate(deviceId, targetVersion);
    return { status: 'command_sent', command: 'OTA_UPDATE', targetVersion };
  }
}
