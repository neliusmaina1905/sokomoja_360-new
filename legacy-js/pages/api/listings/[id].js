// pages/api/listings/[id].js

import dbConnect from '@/lib/db'
import Listing    from '@/models/Listing'
import { getUserFromReq } from '@/lib/auth'

export default async function handler(req, res) {
  const { id } = req.query

  // ─── PATCH: report, dismiss or change status ─────────────────────────
  if (req.method === 'PATCH') {
    const { reportReason, dismissReport, reportDate, status } = req.body
    const me = await getUserFromReq(req, res)
    if (!me) {
      return res.status(401).json({ message: 'Not authenticated' })
    }

    await dbConnect()

    // 1) Buyer → flag/report
    if (reportReason) {
      if (me.role !== 'buyer') {
        return res.status(403).json({ message: 'Forbidden: Buyers only' })
      }

      const pushResult = await Listing.updateOne(
        { _id: id },
        {
          $push: {
            reports: {
              user:      me._id,
              reason:    reportReason,
              createdAt: new Date(),
            }
          }
        }
      )

      if (pushResult.matchedCount === 0) {
        return res.status(404).json({ message: 'Listing not found' })
      }

      const updated = await Listing.findById(id)
        .populate('seller', 'fullName email')
        .lean()

      return res.status(200).json(updated)
    }

    // 2) Admin → dismiss a single report
    if (dismissReport) {
      if (me.role !== 'admin') {
        return res.status(403).json({ message: 'Forbidden: Admins only' })
      }

      // parse the incoming ISO string into a Date
      const targetDate = new Date(reportDate)
      const pullResult = await Listing.updateOne(
        { _id: id },
        {
          $pull: {
            reports: { createdAt: targetDate }
          }
        }
      )

      if (pullResult.matchedCount === 0) {
        return res.status(404).json({ message: 'Listing not found' })
      }

      const updated = await Listing.findById(id)
        .populate('seller', 'fullName email')
        .lean()

      return res.status(200).json(updated)
    }

    // 3) Admin → change listing status (approve / reject / suspend / etc)
    if (status) {
      if (me.role !== 'admin') {
        return res.status(403).json({ message: 'Forbidden: Admins only' })
      }

      const setResult = await Listing.updateOne(
        { _id: id },
        { $set: { status } }
      )

      if (setResult.matchedCount === 0) {
        return res.status(404).json({ message: 'Listing not found' })
      }

      const updated = await Listing.findById(id)
        .populate('seller', 'fullName email')
        .lean()

      return res.status(200).json(updated)
    }

    // nothing matched
    return res
      .status(400)
      .json({ message: 'Invalid PATCH payload: expected reportReason, dismissReport or status' })
  }

  // ─── GET: return listing details ───────────────────────────────
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET', 'PATCH'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  await dbConnect()
  const listing = await Listing
    .findById(id)
    .populate('seller', 'fullName email')
    .lean()

  if (!listing) {
    return res.status(404).json({ message: 'Listing not found' })
  }

  return res.status(200).json(listing)
}
