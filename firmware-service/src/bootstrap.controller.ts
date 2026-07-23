import { Controller, Get, Param, Req } from '@nestjs/common';
import { Request } from 'express';

@Controller('devices')
export class BootstrapController {
  @Get(':deviceId/bootstrap')
  getBootstrap(@Param('deviceId') deviceId: string, @Req() req: Request) {
    // Determine the server IP from the request to tell the device where to download firmware
    const host = req.get('host') || 'localhost:8080';
    
    return {
      deviceId: deviceId,
      mqtt: {
        host: 'broker.hivemq.com',
        port: 1883,
        username: '', // Public broker doesn't need auth, but we keep the structure
        password: '',
      },
      firmware: {
        latestVersion: '1.1.0',
        downloadUrl: `http://${host}/firmware/latest.bin`,
      },
    };
  }
}
