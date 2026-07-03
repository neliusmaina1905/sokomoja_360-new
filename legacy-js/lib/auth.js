// lib/auth.js

import dbConnect from './db'
import User from '@/models/User'
import VerificationToken from '@/models/VerificationToken'
import crypto from 'crypto'
import nodemailer from 'nodemailer'
import jwt from 'jsonwebtoken'

/**
 * Look up a user by email.
 */
export async function getUserByEmail(email) {
  await dbConnect()
  return User.findOne({ email }).lean()
}

/**
 * Create & persist a one-time verification token.
 */
export async function createVerificationToken(userId) {
  await dbConnect()
  const token = crypto.randomBytes(32).toString('hex')
  await VerificationToken.findOneAndUpdate(
    { user: userId },
    { token, createdAt: new Date() },
    { upsert: true, new: true }
  )
  return token
}

/**
 * Send an email via SMTP (configured via .env).
 */
export async function sendEmail({ to, subject, html }) {
  const transporter = nodemailer.createTransport({
    host:   process.env.EMAIL_HOST,
    port:   Number(process.env.EMAIL_PORT),
    secure: process.env.EMAIL_SECURE === 'true',
    auth: {
      user: process.env.EMAIL_USER,
      pass: process.env.EMAIL_PASS,
    }
  })

  await transporter.sendMail({
    from:    process.env.EMAIL_USER,
    to,
    subject,
    html
  })
}

/**
 * Extracts user from request by verifying JWT.
 * Looks in Authorization header (Bearer) or `token` cookie.
 * Returns `null` if no valid token or user not found.
 */
export async function getUserFromReq(req, res) {
  try {
    const authHeader = req.headers.authorization
    let token = authHeader?.startsWith('Bearer ')
      ? authHeader.slice(7)
      : req.cookies?.token

    if (!token) return null

    const { userId: uid } = jwt.verify(token, process.env.JWT_SECRET)
    if (!uid) return null

    await dbConnect()
    const userDoc = await User.findById(uid).lean()
    if (!userDoc) return null

    return {
      ...userDoc,
      userId: userDoc._id.toString(),
    }
  } catch (err) {
    console.error('auth.getUserFromReq error:', err)
    return null
  }
}

/**
 * Suspend or reactivate a user and notify via email.
 */
export default async function suspendUserAndNotify(userId) {
  await dbConnect()
  const user = await User.findById(userId)
  if (!user) {
    throw new Error('User not found')
  }

  // Toggle suspension
  user.suspended = !user.suspended
  await user.save()

  // Send notification email
  const statusText = user.suspended ? 'suspended' : 'reactivated'
  await sendEmail({
    to: user.email,
    subject: `Your account has been ${statusText}`,
    html: `<p>Hello ${user.fullName || ''},</p>
           <p>Your account has been <strong>${statusText}</strong>.</p>`
  })

  return user
}
