// pages/api/messages/thread.js
import dbConnect from '@/lib/db';
import Message from '@/models/Message';

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  await dbConnect();

  const { senderId, receiverId, listingId } = req.query;

  if (!senderId || !receiverId || !listingId) {
    return res.status(400).json({ message: 'Missing required query parameters' });
  }

  try {
    const messages = await Message.find({
      listingId,
      $or: [
        { senderId, receiverId },
        { senderId: receiverId, receiverId: senderId }
      ]
    }).sort({ timestamp: 1 }); // oldest to newest

    res.status(200).json({ messages });
  } catch (err) {
    console.error('Fetch thread error:', err);
    res.status(500).json({ message: 'Failed to fetch messages' });
  }
}
