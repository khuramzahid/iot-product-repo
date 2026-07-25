import { Injectable, OnModuleInit } from '@nestjs/common';
import * as mqtt from 'mqtt';
import { DeviceStateService } from './device-state.service';
import { WsGateway } from './ws.gateway';

@Injectable()
export class MqttService implements OnModuleInit {
  private client: mqtt.MqttClient;
  private readonly brokerProtocol = process.env.MQTT_PROTOCOL || 'mqtt';
  private readonly brokerHost = process.env.MQTT_HOST || 'broker.hivemq.com';
  private readonly brokerPort = process.env.MQTT_PORT || '1883';
  private readonly brokerUrl = `${this.brokerProtocol}://${this.brokerHost}:${this.brokerPort}`;
  private readonly username = process.env.MQTT_USERNAME || ''; 
  private readonly password = process.env.MQTT_PASSWORD || ''; 

  constructor(
    private stateService: DeviceStateService,
    private wsGateway: WsGateway,
  ) {}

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

    this.client.on('message', async (topic, message) => {
      // topic format: iot/deviceId/state
      const parts = topic.split('/');
      if (parts.length === 3 && parts[2] === 'state') {
        const deviceId = parts[1];
        const payload = message.toString();
        // payload is expected to be ON or OFF, but we store it
        const ledState = payload === 'ON' ? 'ON' : 'OFF';

        const stateUpdate = {
          led: ledState,
          online: true,
          lastSeen: new Date().toISOString(),
        };

        // Update state in database
        await this.stateService.updateState(deviceId, stateUpdate);
        console.log(`[MQTT] State update for ${deviceId}: ${ledState}`);

        // Push to WebSocket — find device owner and send update
        const ownerId = await this.stateService.getDeviceOwner(deviceId);
        if (ownerId) {
          this.wsGateway.pushToUser(ownerId, {
            type: 'state_update',
            deviceId,
            data: stateUpdate,
          });
          console.log(`[MQTT→WS] Pushed state update to user ${ownerId}`);
        }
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
