/**
 * Migration script for Firmware Service
 * Creates the device_id_pool table
 * 
 * Usage: npx ts-node scripts/migrate.ts
 */
import pg from 'pg';

async function migrate() {
  const pool = new pg.Pool({
    connectionString: process.env.DATABASE_URL || 'postgresql://iot_admin:iot_password@localhost:5432/firmware_db',
  });

  console.log('[MIGRATE] Connecting to database...');

  try {
    await pool.query(`
      CREATE TABLE IF NOT EXISTS device_id_pool (
        id SERIAL PRIMARY KEY,
        device_id VARCHAR(20) UNIQUE NOT NULL,
        allocated BOOLEAN DEFAULT FALSE,
        allocated_at TIMESTAMPTZ
      );
    `);

    console.log('[MIGRATE] ✓ device_id_pool table created (or already exists).');
  } catch (err) {
    console.error('[MIGRATE] ✗ Migration failed:', err);
    process.exit(1);
  } finally {
    await pool.end();
  }

  console.log('[MIGRATE] Done.');
}

migrate();
