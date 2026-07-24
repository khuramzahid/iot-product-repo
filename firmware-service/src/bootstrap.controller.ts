import { Controller, Get, Param, Req } from '@nestjs/common';
import type { Request } from 'express';

@Controller('devices')
export class BootstrapController {
  @Get(':deviceId/bootstrap')
  getBootstrap(@Param('deviceId') deviceId: string, @Req() req: Request) {
    // Determine the server IP from the request to tell the device where to download firmware
    const host = req.get('host') || 'localhost:8080';
    
    return {
      deviceId: deviceId,
      mqtt: {
        protocol: process.env.MQTT_PROTOCOL || 'mqtt',
        host: process.env.MQTT_HOST || 'broker.hivemq.com',
        port: parseInt(process.env.MQTT_PORT || '1883', 10),
        username: process.env.MQTT_USERNAME || '',
        password: process.env.MQTT_PASSWORD || '',
      },
      firmware: {
        latestVersion: '1.1.0',
        downloadUrl: `http://${host}/firmware/latest.bin`,
      },
    };
  }
}
