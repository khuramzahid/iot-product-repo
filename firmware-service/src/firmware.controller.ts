import { Controller, Get, Res, NotFoundException } from '@nestjs/common';
import type { Response } from 'express';
import * as path from 'path';
import * as fs from 'fs';

@Controller('firmware')
export class FirmwareController {
  @Get('version')
  getVersion() {
    return { version: '1.1.0' };
  }

  @Get('latest.bin')
  getLatestBin(@Res() res: Response) {
    // Determine the path to the firmware directory
    const firmwarePath = path.join(process.cwd(), 'firmware', 'latest.bin');
    
    if (fs.existsSync(firmwarePath)) {
      res.sendFile(firmwarePath);
    } else {
      // If we are testing locally without a firmware file, we just send a 404
      // In a real scenario, this would serve the binary built by Arduino IDE.
      throw new NotFoundException('Firmware binary not found on server.');
    }
  }
}
