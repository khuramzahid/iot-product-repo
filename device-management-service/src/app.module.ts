import { Module } from '@nestjs/common';
import { AppController } from './app.controller';
import { AppService } from './app.service';
import { DeviceController } from './device.controller';
import { DeviceStateService } from './device-state.service';
import { MqttService } from './mqtt.service';

@Module({
  imports: [],
  controllers: [AppController, DeviceController],
  providers: [AppService, DeviceStateService, MqttService],
})
export class AppModule {}
