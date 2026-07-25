/**
 * Migration script for Device Management Service
 * Creates users and devices tables
 * 
 * Usage: npx ts-node scripts/migrate.ts
 */
import pg from 'pg';

async function migrate() {
  const pool = new pg.Pool({
    connectionString: process.env.DATABASE_URL || 'postgresql://iot_admin:iot_password@localhost:5432/device_management_db',
  });

  console.log('[MIGRATE] Connecting to database...');

  try {
    // Users table
    await pool.query(`
      CREATE TABLE IF NOT EXISTS users (
        id SERIAL PRIMARY KEY,
        email VARCHAR(255) UNIQUE NOT NULL,
        password_hash VARCHAR(255) NOT NULL,
        created_at TIMESTAMPTZ DEFAULT NOW()
      );
    `);
    console.log('[MIGRATE] ✓ users table created (or already exists).');

    // Devices table
    await pool.query(`
      CREATE TABLE IF NOT EXISTS devices (
        id SERIAL PRIMARY KEY,
        device_id VARCHAR(20) UNIQUE NOT NULL,
        allocated BOOLEAN DEFAULT FALSE,
        claimed BOOLEAN DEFAULT FALSE,
        claimed_by INTEGER REFERENCES users(id) ON DELETE SET NULL,
        firmware_version VARCHAR(20),
        hostname VARCHAR(100),
        online BOOLEAN DEFAULT FALSE,
        last_seen TIMESTAMPTZ,
        led_state VARCHAR(10) DEFAULT 'OFF'
      );
    `);
    console.log('[MIGRATE] ✓ devices table created (or already exists).');
  } catch (err) {
    console.error('[MIGRATE] ✗ Migration failed:', err);
    process.exit(1);
  } finally {
    await pool.end();
  }

  console.log('[MIGRATE] Done.');
}

migrate();
