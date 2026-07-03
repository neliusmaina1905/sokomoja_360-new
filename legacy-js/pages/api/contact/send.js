import nodemailer from 'nodemailer';

export default async function handler(req, res) {
  if (req.method !== 'POST') {
    return res.status(405).json({ message: 'Only POST requests allowed' });
  }

  const { sellerEmail, buyerName, buyerEmail, message } = req.body;

  if (!sellerEmail || !buyerName || !buyerEmail || !message) {
    return res.status(400).json({ message: 'Missing required fields' });
  }

  try {
    const transporter = nodemailer.createTransport({
      host: process.env.EMAIL_HOST,
      port: parseInt(process.env.EMAIL_PORT),
      secure: process.env.EMAIL_SECURE === 'true',
      auth: {
        user: process.env.EMAIL_USER,
        pass: process.env.EMAIL_PASS
      }
    });

    await transporter.sendMail({
      from: `"${buyerName}" <${buyerEmail}>`,
      to: sellerEmail,
      subject: `New Inquiry from ${buyerName}`,
      text: message,
      html: `<p><strong>From:</strong> ${buyerName} (${buyerEmail})</p><p>${message}</p>`
    });

    res.status(200).json({ message: 'Email sent successfully' });
  } catch (err) {
    console.error('Email send error:', err);
    res.status(500).json({ message: 'Failed to send email' });
  }
}
