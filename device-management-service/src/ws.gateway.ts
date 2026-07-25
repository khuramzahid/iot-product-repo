import { Injectable, OnModuleInit } from '@nestjs/common';
import { WebSocketServer } from 'ws';
import jwt from 'jsonwebtoken';
import type { IncomingMessage } from 'http';
import type { WebSocket } from 'ws';

interface AuthenticatedClient {
  ws: WebSocket;
  userId: number;
  email: string;
}

@Injectable()
export class WsGateway implements OnModuleInit {
  private wss: WebSocketServer;
  private clients: Map<number, AuthenticatedClient[]> = new Map();

  onModuleInit() {
    // Create a standalone WebSocket server on port 3001
    // This runs alongside the NestJS HTTP server on port 3000
    this.wss = new WebSocketServer({ port: 3001 });

    this.wss.on('connection', (ws: WebSocket, req: IncomingMessage) => {
      this.handleConnection(ws, req);
    });

    console.log('[WS Gateway] WebSocket server started on port 3001');
  }

  private handleConnection(ws: WebSocket, req: IncomingMessage) {
    // Extract token from query string: ws://host:3001?token=xxx
    const url = new URL(req.url || '', `http://${req.headers.host}`);
    const token = url.searchParams.get('token');

    if (!token) {
      console.log('[WS Gateway] Connection rejected: no token provided');
      ws.close(4001, 'Authentication required');
      return;
    }

    const secret = process.env.JWT_SECRET || 'default-secret';

    try {
      const decoded = jwt.verify(token, secret) as { userId: number; email: string };

      const client: AuthenticatedClient = {
        ws,
        userId: decoded.userId,
        email: decoded.email,
      };

      // Add to clients map
      if (!this.clients.has(decoded.userId)) {
        this.clients.set(decoded.userId, []);
      }
      this.clients.get(decoded.userId)!.push(client);

      console.log(`[WS Gateway] Client connected: ${decoded.email} (userId: ${decoded.userId})`);

      // Send welcome message
      ws.send(JSON.stringify({
        type: 'connected',
        message: 'WebSocket connection established',
      }));

      // Handle disconnect
      ws.on('close', () => {
        const userClients = this.clients.get(decoded.userId);
        if (userClients) {
          const index = userClients.indexOf(client);
          if (index > -1) {
            userClients.splice(index, 1);
          }
          if (userClients.length === 0) {
            this.clients.delete(decoded.userId);
          }
        }
        console.log(`[WS Gateway] Client disconnected: ${decoded.email}`);
      });

      ws.on('error', (err) => {
        console.error(`[WS Gateway] Client error (${decoded.email}):`, err.message);
      });
    } catch {
      console.log('[WS Gateway] Connection rejected: invalid token');
      ws.close(4001, 'Invalid or expired token');
    }
  }

  /**
   * Push a message to all WebSocket connections belonging to a specific user.
   */
  pushToUser(userId: number, data: any) {
    const userClients = this.clients.get(userId);
    if (!userClients || userClients.length === 0) return;

    const message = JSON.stringify(data);
    for (const client of userClients) {
      if (client.ws.readyState === 1) { // WebSocket.OPEN
        client.ws.send(message);
      }
    }
  }

  /**
   * Push a message to all connected clients (broadcast).
   */
  broadcast(data: any) {
    const message = JSON.stringify(data);
    for (const [, userClients] of this.clients) {
      for (const client of userClients) {
        if (client.ws.readyState === 1) {
          client.ws.send(message);
        }
      }
    }
  }
}
