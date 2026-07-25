/**
 * Seed script for Firmware Service
 * Seeds 1,000 device IDs (DEVICE-000001 through DEVICE-001000)
 * 
 * Usage: npx ts-node scripts/seed.ts
 */
import pg from 'pg';

async function seed() {
  const pool = new pg.Pool({
    connectionString: process.env.DATABASE_URL || 'postgresql://iot_admin:iot_password@localhost:5432/firmware_db',
  });

  console.log('[SEED] Connecting to database...');

  const BATCH_SIZE = 100;
  const TOTAL_DEVICES = 1000;

  try {
    let inserted = 0;

    for (let batch = 0; batch < TOTAL_DEVICES / BATCH_SIZE; batch++) {
      const values: string[] = [];
      const params: string[] = [];
      let paramIndex = 1;

      for (let i = 0; i < BATCH_SIZE; i++) {
        const deviceNum = batch * BATCH_SIZE + i + 1;
        const deviceId = `DEVICE-${String(deviceNum).padStart(6, '0')}`;
        params.push(`($${paramIndex})`);
        values.push(deviceId);
        paramIndex++;
      }

      const result = await pool.query(
        `INSERT INTO device_id_pool (device_id) VALUES ${params.join(', ')} ON CONFLICT (device_id) DO NOTHING`,
        values,
      );

      inserted += result.rowCount || 0;
    }

    console.log(`[SEED] ✓ Inserted ${inserted} new device IDs (${TOTAL_DEVICES} total attempted).`);
  } catch (err) {
    console.error('[SEED] ✗ Seeding failed:', err);
    process.exit(1);
  } finally {
    await pool.end();
  }

  console.log('[SEED] Done.');
}

seed();
