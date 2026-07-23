import { Injectable, OnModuleInit } from '@nestjs/common';
import * as mqtt from 'mqtt';
import { DeviceStateService } from './device-state.service';

@Injectable()
export class MqttService implements OnModuleInit {
  private client: mqtt.MqttClient;
  private readonly brokerUrl = 'mqtts://6f47e0c2d52b468b8260eab7dae9544a.s1.eu.hivemq.cloud:8883';
  private readonly username = 'HIVEMQ_TEST_USER'; // Adjust to your HiveMQ credentials
  private readonly password = '12345678';         // Adjust to your HiveMQ credentials

  constructor(private stateService: DeviceStateService) {}

  onModuleInit() {
    this.connect();
  }

  private connect() {
    console.log('Connecting to MQTT Broker...');
    this.client = mqtt.connect(this.brokerUrl, {
      username: this.username,
      password: this.password,
      clientId: `dms_${Math.random().toString(16).substr(2, 8)}`,
    });

    this.client.on('connect', () => {
      console.log('Connected to MQTT Broker.');
      // Subscribe to all device state topics
      this.client.subscribe('iot/+/state', (err) => {
        if (!err) {
          console.log('Subscribed to state topics.');
        } else {
          console.error('Subscription error:', err);
        }
      });
    });

    this.client.on('message', (topic, message) => {
      // topic format: iot/deviceId/state
      const parts = topic.split('/');
      if (parts.length === 3 && parts[2] === 'state') {
        const deviceId = parts[1];
        const payload = message.toString();
        // payload is expected to be ON or OFF, but we store it
        const ledState = payload === 'ON' ? 'ON' : 'OFF';
        this.stateService.updateState(deviceId, {
          led: ledState,
          online: true,
          lastSeen: new Date().toISOString(),
        });
        console.log(`[MQTT] State update for ${deviceId}: ${ledState}`);
      }
    });

    this.client.on('error', (err) => {
      console.error('MQTT Error:', err);
    });
  }

  public publishCommand(deviceId: string, command: string) {
    const topic = `iot/${deviceId}/command`;
    this.client.publish(topic, command, { qos: 1 }, (err) => {
      if (err) {
        console.error(`Failed to publish command to ${topic}`, err);
      } else {
        console.log(`[MQTT] Published to ${topic}: ${command}`);
      }
    });
  }

  public publishUpdate(deviceId: string, version: string) {
    const topic = `iot/${deviceId}/update`;
    const payload = JSON.stringify({ version });
    this.client.publish(topic, payload, { qos: 1 }, (err) => {
      if (err) {
        console.error(`Failed to publish update to ${topic}`, err);
      } else {
        console.log(`[MQTT] Published to ${topic}: ${payload}`);
      }
    });
  }
}
