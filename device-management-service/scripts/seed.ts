/**
 * Seed script for Device Management Service
 * Syncs device IDs from the firmware service's pool into the devices table
 * 
 * Usage: npx ts-node scripts/seed.ts
 * 
 * This seeds the same 1,000 device IDs that the firmware service pool contains,
 * so the DMS knows about all valid device IDs for claiming purposes.
 */
import pg from 'pg';

async function seed() {
  const pool = new pg.Pool({
    connectionString: process.env.DATABASE_URL || 'postgresql://iot_admin:iot_password@localhost:5432/device_management_db',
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
        `INSERT INTO devices (device_id) VALUES ${params.join(', ')} ON CONFLICT (device_id) DO NOTHING`,
        values,
      );

      inserted += result.rowCount || 0;
    }

    console.log(`[SEED] ✓ Inserted ${inserted} new devices (${TOTAL_DEVICES} total attempted).`);
  } catch (err) {
    console.error('[SEED] ✗ Seeding failed:', err);
    process.exit(1);
  } finally {
    await pool.end();
  }

  console.log('[SEED] Done.');
}

seed();
