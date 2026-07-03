import { Server } from 'socket.io';

let onlineUsers = new Set();
let unreadMessageCount = {};

export default function handler(req, res) {
  if (!res.socket.server.io) {
    const io = new Server(res.socket.server, {
      path: '/api/socket'
    });

    res.socket.server.io = io;

    io.on('connection', (socket) => {
      console.log('⚡ New client connected');

      socket.on('online', (userId) => {
        socket.userId = userId;
        onlineUsers.add(userId);
        io.emit('online-users', Array.from(onlineUsers));
      });

      socket.on('disconnect', () => {
        if (socket.userId) {
          onlineUsers.delete(socket.userId);
          io.emit('online-users', Array.from(onlineUsers));
        }
      });

      socket.on('typing', (data) => {
        socket.broadcast.emit('user-typing', data);
      });

      socket.on('send-message', (message) => {
        const { receiverId } = message;

        if (!unreadMessageCount[receiverId]) {
          unreadMessageCount[receiverId] = 0;
        }
        unreadMessageCount[receiverId] += 1;

        socket.broadcast.emit('receive-message', message);
      });
    });

    console.log('✅ Socket server initialized');
  }

  res.end();
}
