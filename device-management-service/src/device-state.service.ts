import { Injectable } from '@nestjs/common';

@Injectable()
export class DeviceStateService {
  private states: Map<string, any> = new Map();

  updateState(deviceId: string, state: any) {
    this.states.set(deviceId, { ...this.states.get(deviceId), ...state });
  }

  getState(deviceId: string) {
    return this.states.get(deviceId) || { online: false };
  }
}
