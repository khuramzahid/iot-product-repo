import {
  Controller,
  Post,
  Get,
  Body,
  Req,
  UseGuards,
  HttpException,
  HttpStatus,
} from '@nestjs/common';
import pool from './database';
import { AuthGuard } from './auth.guard';

@Controller('devices')
export class DeviceClaimController {
  @Post('claim')
  @UseGuards(AuthGuard)
  async claimDevice(@Req() req: any, @Body() body: { deviceId: string }) {
    const { deviceId } = body;
    const userId = req.user.userId;

    if (!deviceId) {
      throw new HttpException(
        'deviceId is required',
        HttpStatus.BAD_REQUEST,
      );
    }

    // Check device exists
    const deviceResult = await pool.query(
      'SELECT id, device_id, claimed, claimed_by FROM devices WHERE device_id = $1',
      [deviceId],
    );

    if (deviceResult.rows.length === 0) {
      throw new HttpException(
        'Device not found. Please check the Device ID.',
        HttpStatus.NOT_FOUND,
      );
    }

    const device = deviceResult.rows[0];

    // Check not already claimed
    if (device.claimed) {
      throw new HttpException(
        'This device has already been claimed by another user.',
        HttpStatus.CONFLICT,
      );
    }

    // Claim the device
    await pool.query(
      'UPDATE devices SET claimed = TRUE, claimed_by = $1 WHERE device_id = $2',
      [userId, deviceId],
    );

    console.log(`[CLAIM] Device ${deviceId} claimed by user ${userId}`);

    return {
      message: 'Device claimed successfully',
      deviceId,
    };
  }

  @Get('my-devices')
  @UseGuards(AuthGuard)
  async getMyDevices(@Req() req: any) {
    const userId = req.user.userId;

    const result = await pool.query(
      `SELECT device_id, firmware_version, hostname, online, last_seen, led_state
       FROM devices
       WHERE claimed_by = $1
       ORDER BY device_id ASC`,
      [userId],
    );

    return result.rows.map((row) => ({
      deviceId: row.device_id,
      firmwareVersion: row.firmware_version || 'Unknown',
      hostname: row.hostname || '',
      online: row.online,
      lastSeen: row.last_seen,
      ledState: row.led_state || 'OFF',
    }));
  }
}
