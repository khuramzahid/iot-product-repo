import { Controller, Post, HttpException, HttpStatus } from '@nestjs/common';
import pool from './database';

@Controller('devices')
export class ProvisionController {
  @Post('provision')
  async provision() {
    const client = await pool.connect();

    try {
      await client.query('BEGIN');

      // Select the first unallocated device ID (with row lock to prevent races)
      const result = await client.query(
        `UPDATE device_id_pool 
         SET allocated = TRUE, allocated_at = NOW() 
         WHERE id = (
           SELECT id FROM device_id_pool 
           WHERE allocated = FALSE 
           ORDER BY id ASC 
           LIMIT 1 
           FOR UPDATE SKIP LOCKED
         )
         RETURNING device_id`,
      );

      if (result.rows.length === 0) {
        await client.query('ROLLBACK');
        throw new HttpException(
          'No device IDs available in pool. Contact administrator.',
          HttpStatus.CONFLICT,
        );
      }

      await client.query('COMMIT');

      const deviceId = result.rows[0].device_id;
      console.log(`[PROVISION] Allocated device ID: ${deviceId}`);

      return { deviceId };
    } catch (err) {
      await client.query('ROLLBACK');
      if (err instanceof HttpException) throw err;
      console.error('[PROVISION] Error:', err);
      throw new HttpException(
        'Failed to provision device',
        HttpStatus.INTERNAL_SERVER_ERROR,
      );
    } finally {
      client.release();
    }
  }
}
