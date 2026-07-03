// pages/api/test-email.js
import sendEmail from '@/lib/sendEmail';

export default async function handler(req, res) {
  try {
    await sendEmail({
      to: 'you@example.com',
      subject: 'Test email from SokoMoja360',
      html: '<p>This is a test.</p>',
    });
    res.status(200).json({ message: 'Email sent' });
  } catch (err) {
    console.error('❌ Test email failed:', err);
    res.status(500).json({ message: 'Email send error' });
  }
}
