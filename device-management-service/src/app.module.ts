import { Module } from '@nestjs/common';
import { AppController } from './app.controller';
import { AppService } from './app.service';
import { AuthController } from './auth.controller';
import { DeviceController } from './device.controller';
import { DeviceClaimController } from './device-claim.controller';
import { DeviceStateService } from './device-state.service';
import { MqttService } from './mqtt.service';
import { WsGateway } from './ws.gateway';

@Module({
  imports: [],
  controllers: [AppController, AuthController, DeviceController, DeviceClaimController],
  providers: [AppService, DeviceStateService, MqttService, WsGateway],
})
export class AppModule {}
