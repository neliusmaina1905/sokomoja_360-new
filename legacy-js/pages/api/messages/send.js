// pages/api/messages/send.js
import dbConnect from '@/lib/db';
import Message from '@/models/Message';

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Method not allowed' });
  }

  try {
    await dbConnect();

    const { senderId, receiverId, listingId, content } = req.body;

    if (!senderId || !receiverId || !listingId || !content) {
      return res.status(400).json({ message: 'Missing fields' });
    }

    const message = new Message({
      senderId,
      receiverId,
      listingId,
      content
    });

    await message.save();

    res.status(200).json({ message: 'Message sent successfully' });
  } catch (err) {
    console.error('Send message error:', err);
    res.status(500).json({ message: 'Failed to send message' });
  }
}
