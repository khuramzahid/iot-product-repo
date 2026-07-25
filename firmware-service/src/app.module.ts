import { Module } from '@nestjs/common';
import { AppController } from './app.controller';
import { AppService } from './app.service';
import { BootstrapController } from './bootstrap.controller';
import { FirmwareController } from './firmware.controller';
import { ProvisionController } from './provision.controller';

@Module({
  imports: [],
  controllers: [AppController, BootstrapController, FirmwareController, ProvisionController],
  providers: [AppService],
})
export class AppModule {}
