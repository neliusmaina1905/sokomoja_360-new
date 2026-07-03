// pages/api/permits.js

import dbConnect from '@/lib/db'
import BusinessPermit from '@/models/BusinessPermit'

// Since this API runs server‐side only, we can read the JSON file directly:
import permitFees from '@/data/permitFees.json'

export default async function handler(req, res) {
  await dbConnect()

  if (req.method === 'POST') {
    try {
      const {
        county,
        constituency,
        ward,
        businessName,
        applicantName,
        permitType,
        documents
      } = req.body

      // Basic server‐side validation:
      if (!county || !constituency || !ward) {
        return res.status(400).json({ error: 'Missing location fields' })
      }
      if (!businessName || !applicantName || !permitType) {
        return res.status(400).json({ error: 'Missing required permit fields' })
      }

      // 1) Ensure this county has a fee schedule loaded
      const countyFees = permitFees[county]
      if (!countyFees) {
        return res.status(400).json({ error: `No fee schedule for county "${county}"` })
      }

      // 2) Ensure the permitType exists under this county
      const serverFeeAmount = countyFees[permitType]
      if (typeof serverFeeAmount !== 'number') {
        return res.status(400).json({ error: `Permit type "${permitType}" not valid for county "${county}"` })
      }

      // 3) Build the new permit document, using server‐computed fee
      const newPermit = await BusinessPermit.create({
        county,
        businessName,
        permitType,
        applicantName,
        amount: serverFeeAmount,
        documents: Array.isArray(documents) ? documents : [],
        status: 'submitted',
        validUntil: null, // or compute a renewal date if needed
        createdBy: null   // wire up your actual user ID if you have auth
      })

      return res.status(201).json({ success: true, id: newPermit._id })
    } catch (err) {
      console.error('Error creating BusinessPermit:', err)
      return res.status(500).json({ error: 'Server error while creating permit' })
    }
  } else {
    res.setHeader('Allow', ['POST'])
    return res.status(405).json({ error: `Method ${req.method} not allowed` })
  }
}
